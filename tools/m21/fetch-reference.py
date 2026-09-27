"""Fetch only the previously selected, pinned module; never update its version."""
import hashlib
import json
from pathlib import Path
from urllib.request import urlopen

lock = json.loads(Path('docs/development/planning/post-m12/cpan-candidates.json').read_text())['modules'][0]
assert (lock['name'], lock['version']) == ('Class::Accessor::Lite', '0.08')
target = Path('build/m21/reference/Class/Accessor/Lite.pm')
data = target.read_bytes() if target.exists() else urlopen(lock['sourceUrl'], timeout=30).read()
assert hashlib.sha256(data).hexdigest() == lock['sourceSha256'], 'Reference hash mismatch'
target.parent.mkdir(parents=True, exist_ok=True)
target.write_bytes(data)
print('Class::Accessor::Lite 0.08: pinned original verified')
