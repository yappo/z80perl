// Explicit original-module integration check; parsing warnings.pm is costly.
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const cases={
 api:`use warnings ();
BEGIN {warnings::register_categories(map {"Custom$_"} 1..20);}
sub enabled {warnings::enabled_at_level('Custom20',0)}
sub fatal {warnings::fatal_enabled_at_level('Custom20',0)}
sub emit {warnings::warnif_at_level('Custom20',0,$_[0])}
use warnings 'Custom20';
print enabled(),fatal(),":";
emit('custom warning');
{
 use warnings FATAL => 'Custom20';
 print fatal(),":";
 eval {emit('custom fatal');};print $@;
}
{
 no warnings 'Custom20';
 print enabled(),":";
 emit('must not appear');
}
print "ok\\n";`,
 unknown:`use warnings;eval q{use warnings "unknown_category";};print "error:",$@;eval q{use strict "unknown_tag";};print "strict:",$@;`,
};
const name=process.argv[2]??'api';if(!(name in cases))throw Error('Choose api or unknown');
const modules=Object.fromEntries(['warnings',...(name==='unknown'?['strict','Carp','Exporter','Exporter/Heavy']:[])].map(n=>['lib/'+n+'.pm',fs.readFileSync('build/m0/reference/perl-5.44.0/lib/'+n+'.pm','utf8')]));
const code=cases[name],ref=reference('original-'+name,code,modules),imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json','utf8'));
if(name==='api')assert.equal(ref.stdout,'10:1:custom fatal at case.pl line 12.\n0:ok\n');
if(process.argv[3]==='reference'){console.log(ref);process.exit(0);}
const inputs=Object.entries(modules).map(([name,body])=>({name,kind:'module',bytes:Buffer.from(body)}));inputs.push({name:'case.pl',bytes:Buffer.from(code)});
const session=await ExecutionSession.create(metadata,imageText,inputs,{maxTstates:3_000_000_000});session.start('run');while(session.status==='running')session.advance();
const r=session.observe();const actual={status:r.status,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates};const equal=actual.stdout===ref.stdout&&actual.stderr===ref.stderr&&actual.status===(ref.status?'abnormal':'normal');
const result={name,imageSha256:createHash('sha256').update(imageText).digest('hex'),code,reference:ref,actual,equal};
fs.mkdirSync('build/m41',{recursive:true});fs.writeFileSync(`build/m41/original-${name}.json`,JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result,null,2));
// Unknown-category diagnostics are retained as a differential result until
// the unmodified Carp dependency can run. Never discard its differing output.
if(name==='api')assert.ok(equal,'Original warnings API differs from fixed Perl');
