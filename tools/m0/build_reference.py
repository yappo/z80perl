#!/usr/bin/env python3
"""Build the exact official archive named in reference-perl.json locally."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import tempfile
import urllib.request

ROOT = Path(__file__).resolve().parents[2]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--archive', type=Path, help='Previously downloaded official tar.gz')
    ap.add_argument('--jobs', type=int, default=4)
    args = ap.parse_args()
    if args.jobs < 1:
        ap.error('--jobs must be positive')
    lock = json.loads((ROOT / 'reference-perl.json').read_text())
    if not re.fullmatch(r'\d+\.\d+\.\d+', lock['version']):
        raise SystemExit('Unexpected release version')
    directory = ROOT / 'build/m0/reference'
    directory.mkdir(parents=True, exist_ok=True)
    archive = args.archive or directory / ('perl-' + lock['version'] + '.tar.gz')
    if not archive.exists():
        with urllib.request.urlopen(lock['archive_url'], timeout=60) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != lock['archive_sha256']:
            raise SystemExit('Downloaded archive checksum mismatch')
        archive.write_bytes(data)
    if hashlib.sha256(archive.read_bytes()).hexdigest() != lock['archive_sha256']:
        raise SystemExit('Archive checksum mismatch')
    source = directory / ('perl-' + lock['version'])
    # Perl's build makes some source files read-only. Extract afresh rather
    # than writing over a previous build, then replace only this generated tree.
    with tempfile.TemporaryDirectory(prefix='extract-', dir=directory) as staging:
        staging = Path(staging)
        fresh_source = staging / source.name
        with tarfile.open(archive) as tar:
            for member in tar.getmembers():
                dest = (staging / member.name).resolve()
                if (not dest.is_relative_to(fresh_source.resolve())
                        or not (member.isfile() or member.isdir())):
                    raise SystemExit('Unexpected archive member: ' + member.name)
            tar.extractall(staging)
        if source.exists():
            shutil.rmtree(source)
        shutil.move(str(fresh_source), source)
    with (directory / 'configure.log').open('w') as log:
        subprocess.run(['sh', 'Configure', '-des', '-Dprefix=' + str(directory / 'install')],
                       cwd=source, stdout=log, stderr=subprocess.STDOUT, check=True)
    with (directory / 'make.log').open('w') as log:
        subprocess.run(['make', '-j' + str(args.jobs)], cwd=source,
                       stdout=log, stderr=subprocess.STDOUT, check=True)
    print('Built locally; system Perl unchanged. Run tools/m0/check_reference.py next.')


if __name__ == '__main__':
    main()
