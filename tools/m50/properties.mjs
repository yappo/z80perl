import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
// Build-time extraction from the pinned Perl distribution, not a runtime
// oracle. Z80 code will search these immutable boundaries in ROM.
const perl='build/m0/reference/perl-5.44.0/perl',lib='build/m0/reference/perl-5.44.0/lib';
export function checkReferencePerl() {
  try {
    fs.accessSync(perl, fs.constants.X_OK);
    fs.accessSync(lib+'/unicore/version', fs.constants.R_OK);
  } catch (error) {
    throw new Error('Unicode表の生成にはPerl 5.44.0が必要です。python3 tools/m0/build_reference.py を実行してください。', {cause: error});
  }
}
export function properties(){
 const version=fs.readFileSync(lib+'/unicore/version','utf8').trim();if(version!=='17.0.0')throw Error('Unexpected Unicode version '+version);
 const p=spawnSync(perl,['-I'+lib,'-MUnicode::UCD=prop_invlist','-MJSON::PP','-e',String.raw`my %o;for my $p(qw(Alphabetic Word White_Space Decimal_Number XID_Start XID_Continue)){my @a=prop_invlist($p);$o{$p}=\@a}print JSON::PP->new->canonical->encode(\%o);`],{maxBuffer:1024*1024});if(p.status!==0)throw Error(String(p.stderr));
 return {perl:'5.44.0',unicode:version,tables:JSON.parse(p.stdout)};
}
if(process.argv[1]?.endsWith('/properties.mjs')){const r=properties();fs.mkdirSync('build/m50',{recursive:true});fs.writeFileSync('build/m50/properties.json',JSON.stringify(r)+'\n');console.log(Object.fromEntries(Object.entries(r.tables).map(([k,v])=>[k,{boundaries:v.length,bytes:4*v.length}])));}
