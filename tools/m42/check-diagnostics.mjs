// Deliberately report differences; this is not an exact-equality acceptance test.
import fs from 'node:fs';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8');
const metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const cases=[
 ['prototype-near','sub f($){1} f();'],
 ['prototype-multiple','sub f($){1} f(); f(1,2);'],
 ['srand-undef-warning','BEGIN {${^WARNING_BITS}=pack("H*","0000000000000000000004");} my $x; print srand($x);'],
 ['freed-array-length-warning','BEGIN {${^WARNING_BITS}=pack("H*","00000001");}my $r;{my @a=(7);$r=\\$#a;}$$r=2;print defined($$r)?1:0;'],
];
const results=[];
for(const [name,code]of cases){
 const ref=reference('diagnostic-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(code)}],{maxTstates:220_000_000});x.start();while(x.status==='running')x.advance();
 const r=x.observe(),actual={status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr};
 results.push({name,code,reference:ref,actual,equal:ref.stdout===actual.stdout&&ref.stderr===actual.stderr});
}
const result={imageSha256:metadata.imageSha256,results};
fs.writeFileSync('build/m42/diagnostic-differences.json',JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result,null,2));
