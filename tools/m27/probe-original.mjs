// Read pinned original bytes without removing pragmas or substituting modules.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from '../m21/reference.mjs';
const digest=b=>createHash('sha256').update(b).digest('hex');
const original=fs.readFileSync('build/m21/reference/Class/Accessor/Lite.pm');
const lock=JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0];
assert.equal(digest(original),lock.sourceSha256);
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const module=(name,bytes)=>({name:'lib/'+name,kind:'module',bytes});
const cal=module('Class/Accessor/Lite.pm',original);
const strict=module('strict.pm',fs.readFileSync('build/m0/reference/perl-5.44.0/lib/strict.pm'));
const carp=module('Carp.pm',fs.readFileSync('build/m0/reference/perl-5.44.0/lib/Carp.pm'));
const warnings=module('warnings.pm',fs.readFileSync('build/m0/reference/perl-5.44.0/lib/warnings.pm'));
const records=[];
for(const [name,code,modules] of [
 ['original','use Class::Accessor::Lite new=>1,rw=>["value"];my $o=main->new(value=>7);print $o->value;',[cal]],
 ['with-original-strict','use Class::Accessor::Lite new=>1,rw=>["value"];',[cal,strict]],
 ['original-carp','require Carp;',[carp,strict,warnings]],
]){
 const session=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(code)},...modules]);
 session.start();while(session.status==='running')session.advance();
 const r=session.observe();
 records.push({name,code,inputs:modules.map(s=>({name:s.name,length:s.bytes.length,sha256:digest(s.bytes)})),status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates,capacity:r.capacity,associations:r.input.associations});
 console.log(name,JSON.stringify({status:r.status,exitCode:r.exitCode,stderr:r.stderr}));
}
fs.mkdirSync('build/m27',{recursive:true});
const perlRecords=[
 ['normal','use Class::Accessor::Lite new=>1,rw=>["value"];my $o=main->new(value=>7);print $o->value;'],
 ['readonly','use Class::Accessor::Lite new=>1,ro=>["value"];my $o=main->new(value=>7);$o->value(9);'],
 ['writeonly','use Class::Accessor::Lite new=>1,wo=>["value"];my $o=main->new(value=>7);$o->value;'],
].map(([name,code])=>({name,code,...reference(code,{module:true})}));
assert.equal(perlRecords[0].status,0);assert.equal(perlRecords[0].stdout,'7');assert.equal(perlRecords[0].stderr,'');
for(const row of perlRecords.slice(1))assert.notEqual(row.status,0);
const output=process.argv[2]??'build/m27/original-gap.json';
fs.mkdirSync(path.dirname(output),{recursive:true});
fs.writeFileSync(output,JSON.stringify({imageSha256:metadata.imageSha256,moduleVersion:lock.version,records,perlRecords},null,2)+'\n');
