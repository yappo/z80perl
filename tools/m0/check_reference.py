#!/usr/bin/env python3
"""Execute reference cases only on the pinned Perl; no Z80 runtime here."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--perl', type=Path,
                    default=ROOT / 'build/m0/reference/perl-5.44.0/perl')
    ap.add_argument('--lib', type=Path,
                    default=ROOT / 'build/m0/reference/perl-5.44.0/lib')
    ap.add_argument('--output', type=Path, default=ROOT / 'build/m0/reference-results.json')
    args = ap.parse_args()
    env = {k: v for k, v in os.environ.items() if not k.startswith('PERL')}
    env.update(LC_ALL='C', LANG='C')
    command = [str(args.perl.resolve()), '-I' + str(args.lib.resolve())]
    version = subprocess.check_output(command + ['-e', 'print $^V'], env=env, text=True)
    lock = json.loads((ROOT / 'reference-perl.json').read_text())
    if version != 'v' + lock['version']:
        raise SystemExit('Refusing unexpected Perl version: ' + version)
    config = subprocess.check_output(command + ['-MConfig', '-e',
        'print join("\\n", map { "$_=$Config{$_}" } qw(version archname ivsize nvsize cc ccflags))'],
        env=env, text=True)
    case_file = ROOT / 'tests/m0/reference-cases.json'
    cases = json.loads(case_file.read_text())
    results = []
    with tempfile.TemporaryDirectory(prefix='z80-perl-m0-') as directory:
        for case in cases:
            source = case['source']
            if case.get('mode') == 'integer':
                source = 'use integer;\n' + source
            Path(directory, 'case.pl').write_bytes(source.encode('ascii'))
            p = subprocess.run(command + ['case.pl'], cwd=directory, env=env,
                               capture_output=True, timeout=5)
            actual = {'stdout': p.stdout.decode('ascii'), 'stderr': p.stderr.decode('ascii'),
                      'termination': 'normal' if p.returncode == 0 else 'abnormal'}
            results.append({'id': case['id'], 'mode': case.get('mode', 'normal'),
                            'returncode': p.returncode, 'actual': actual,
                            'passed': actual == case['expected']})
    report = {'scope': 'reference Perl only; Z80 acceptance remains pending',
              'version': version, 'config': config.splitlines(),
              'cases_sha256': hashlib.sha256(case_file.read_bytes()).hexdigest(),
              'conditions': lock['comparison'], 'cases': results,
              'all_passed': all(r['passed'] for r in results)}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    for r in results:
        if not r['passed']:
            print(json.dumps(r, indent=2))
    print(f"{version}: {sum(r['passed'] for r in results)}/{len(results)} reference cases passed")
    if not report['all_passed']:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
