#!/usr/bin/env python3
"""Measure Bison tables and probe explicit token streams; never parse Perl source."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
ARRAYS = ('yypact', 'yydefact', 'yypgoto', 'yydefgoto',
          'yytable', 'yycheck', 'yyr1', 'yyr2')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--output', type=Path, default=ROOT / 'build/m0/parser')
    args = ap.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    grammar = ROOT / 'grammar/perly-mini.y'
    generated = output / 'parser.c'
    proc = subprocess.run(['bison', '-v', '-d', '-o', str(generated), str(grammar)],
                          capture_output=True, text=True, check=True)
    if proc.stderr.strip():
        raise RuntimeError('Unexpected Bison diagnostic: ' + proc.stderr)
    source = generated.read_text()
    constants = {name: int(re.search(r'^#define\s+' + name + r'\s+(-?\d+)',
                                    source, re.M).group(1))
                 for name in ('YYFINAL', 'YYLAST', 'YYNTOKENS', 'YYNNTS',
                              'YYNRULES', 'YYNSTATES', 'YYPACT_NINF', 'YYTABLE_NINF')}
    arrays = []
    binary = bytearray()
    for name in ARRAYS:
        body = re.search(r'\b' + name + r'\[\]\s*=\s*\{([^}]+)\}', source, re.S)
        values = [int(x) for x in re.findall(r'-?\d+', body.group(1))]
        if not all(-32768 <= x <= 32767 for x in values):
            raise RuntimeError('Table no longer fits signed 16 bits: ' + name)
        arrays.append({'name': name, 'entries': len(values), 'offset': len(binary),
                       'bytes': len(values) * 2, 'min': min(values), 'max': max(values)})
        for x in values:
            binary.extend((x & 65535).to_bytes(2, 'little'))
    (output / 'tables.bin').write_bytes(binary)
    header = (output / 'parser.h').read_text()
    tokens = {k: int(v) for k, v in re.findall(r'\b([A-Z][A-Z_]+)\s*=\s*(\d+)', header)}
    subprocess.run([os.environ.get('CC', 'cc'), '-o', str(output / 'token-probe'),
                    str(generated)], capture_output=True, text=True, check=True)
    cases = json.loads((ROOT / 'tests/m0/grammar-cases.json').read_text())
    results = []
    for case in cases:
        codes = [tokens[t] if t in tokens else ord(t) for t in case['tokens']]
        r = subprocess.run([str(output / 'token-probe'), *map(str, codes)],
                           capture_output=True, timeout=5)
        accepted = r.returncode == 0
        results.append({'id': case['id'], 'accepted': accepted,
                        'passed': accepted == case['accept']})
    report = {'scope': 'host token-level grammar experiment; not a Z80 interpreter',
              'bison': subprocess.check_output(['bison', '--version'], text=True).splitlines()[0],
              'grammar_sha256': hashlib.sha256(grammar.read_bytes()).hexdigest(),
              'constants': constants, 'arrays': arrays, 'table_bytes': len(binary),
              'table_sha256': hashlib.sha256(binary).hexdigest(),
              'encoding': 'eight arrays in listed order, signed16 little-endian; '
                          'constants/header and Z80 parser code excluded; '
                          'lexer must emit internal terminal numbers, not Bison external codes',
              'conflicts': 0, 'token_cases': results,
              'all_passed': all(x['passed'] for x in results)}
    (output / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))
    if not report['all_passed']:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
