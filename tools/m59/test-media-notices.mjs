// Publish the origins of the actual mounted files, including generated modules.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {mediaLicenseFiles, sampleLicenseFiles} from '../shared/distribution-notices.mjs';
import {cases} from './cases.mjs';

const root = 'build/m0/reference/perl-5.44.0';
const perl = 'https://github.com/Perl/perl5/blob/v5.44.0/';
const generators = {
  'lib/Config.pm': 'configpm', 'lib/Config_heavy.pl': 'configpm',
  'lib/Config_git.pl': 'make_patchnum.pl', 'lib/Errno.pm': 'ext/Errno/Errno_pm.PL',
  'lib/XSLoader.pm': 'dist/XSLoader/XSLoader_pm.PL',
};
const distributions = [
  ['build/m42/distribution/Class-Accessor-Lite-0.08/', 'https://fastapi.metacpan.org/v1/source/KAZUHO/Class-Accessor-Lite-0.08/'],
  ['build/m53/reference/Config-Tiny-2.30/', 'https://fastapi.metacpan.org/v1/source/RSAVAGE/Config-Tiny-2.30/'],
];

export function testMediaNotices(files) {
  const extra = JSON.parse(fs.readFileSync('docs/development/results/m59/prepared-extra-files.json'));
  const byName = new Map(extra.map(file => [file.name, file]));
  const manifest = fs.readFileSync(root + '/MANIFEST', 'utf8').trim().split('\n').map(line => line.split(/\s+/)[0]);
  const byBasename = Map.groupBy(manifest, member => path.basename(member));
  const lines = ['試験媒体に収録したファイルの出典', '',
    '原本のファイル固有の著作権・許諾（PODを含む）は各ファイルに保持しています。',
    'Perl 5.44.0の配布元: https://www.cpan.org/src/5.0/perl-5.44.0.tar.gz',
    'CPANモジュールの著作権表示はmodule-sources.txt、許諾は同じディレクトリに収録しています。', ''];
  for (const {name, bytes} of files) {
    const data = Buffer.from(bytes);
    const digest = createHash('sha256').update(data).digest('hex');
    const fixture = byName.get(name);
    const cpan = distributions.find(([prefix]) => fixture?.source.startsWith(prefix));
    let origin;
    if (cpan && fixture.sha256 === digest) {
      origin = cpan[1] + fixture.source.slice(cpan[0].length);
    } else if (name.startsWith('m59/') && Object.entries(cases).some(([id, code]) =>
      name === 'm59/' + id + '.pl' && data.equals(Buffer.from(code)))) {
      origin = 'z80perl: tools/m59/cases.mjs';
    } else if (generators[name]) {
      const installed = ['lib/Config.pm', 'lib/Config_heavy.pl', 'lib/Config_git.pl'].includes(name)
        ? path.join('build/m59/target-config', name) : path.join(root, name);
      if (data.equals(fs.readFileSync(installed))) origin = '生成元 ' + perl + generators[name];
    } else {
      const candidates = byBasename.get(path.basename(name)) ?? [];
      const member = candidates.find(p => fs.existsSync(path.join(root, p)) && data.equals(fs.readFileSync(path.join(root, p))));
      if (member) origin = perl + member;
    }
    lines.push(name + '  ' + digest, origin ?? '追加の入力。既知の配布原本との一致を確認できません。', '');
  }
  return {'test-media-sources.txt': lines.join('\n')};
}

export function licensedTestFiles(files) {
  return [...sampleLicenseFiles(), ...mediaLicenseFiles(testMediaNotices(files)), ...files];
}
