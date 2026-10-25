// Run unchanged pinned modules. Raw output is ignored under build/m42.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const pin=JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0];
const cal=fs.readFileSync('build/m21/reference/Class/Accessor/Lite.pm');
assert.equal(createHash('sha256').update(cal).digest('hex'),pin.sourceSha256);
const modules={'lib/Class/Accessor/Lite.pm':cal,...Object.fromEntries(['strict','warnings','Carp','Exporter','Exporter/Heavy'].map(n=>['lib/'+n+'.pm',fs.readFileSync('build/m0/reference/perl-5.44.0/lib/'+n+'.pm')]))};
const cases={
 normal:`package Demo;use Class::Accessor::Lite(new=>1,rw=>['n'],ro=>['r'],wo=>['w']);package main;my $a=Demo->new(n=>1,r=>8);print $a->n,":",$a->r,"\\n";$a->n(7);print $a->n,"\\n";$a->n(2,3);print join(':',@{$a->n}),"\\n";$a->w(9);print $a->{w},"\\n";my $b=Demo->new({n=>4,r=>5});print $b->n,":",$b->r,"\\n";`,
 errors:`package Demo;use Class::Accessor::Lite(new=>1,ro=>['r'],wo=>['w']);package main;my $a=Demo->new(r=>1);eval{$a->r(2)};print "ro:",$@;eval{$a->w};print "wo:",$@;print "continued\\n";`,
 unknown:`use warnings;eval q{use warnings "unknown_category";};print "error:",$@;eval q{use strict "unknown_tag";};print "strict:",$@;`,
 carp:'require Carp;print "loaded\\n";',
};
const name=process.argv[2]??'normal';assert.ok(name in cases,'Unknown case');
const code=cases[name],ref=reference('original-'+name,code,modules);
if(process.argv[3]==='reference'){console.log(ref);process.exit(0);}
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const inputs=Object.entries(modules).map(([name,bytes])=>({name,kind:'module',bytes}));inputs.push({name:'case.pl',bytes:Buffer.from(code)});
const x=await ExecutionSession.create(metadata,imageText,inputs,{maxTstates:3_000_000_000});x.start('run');while(x.status==='running')x.advance();
const r=x.observe(),actual={status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates};
const equal=actual.stdout===ref.stdout&&actual.stderr===ref.stderr&&actual.status===(ref.status?'abnormal':'normal');
const result={name,imageSha256:metadata.imageSha256,code,reference:ref,actual,equal};
fs.mkdirSync('build/m42',{recursive:true});fs.writeFileSync(`build/m42/original-${name}.json`,JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result,null,2));
