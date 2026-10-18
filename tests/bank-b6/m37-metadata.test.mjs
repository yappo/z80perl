import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m37/reference.mjs';
const cases=[
 ['whole',String.raw`"xabcY" =~ /(a)(b)(c)/;print $&,":",$1,":",$2,":",$3;`],
 ['sides',String.raw`"xabcY" =~ /abc/;print $\x60,":",$&,":",$';`.replace('\\x60','`')],
 ['offsets',String.raw`"xabcY" =~ /(a)(b)(c)/;print join(":",@-),";",join(":",@+);`],
 ['unmatched',String.raw`"ab" =~ /(a)(z)?(b)(q)?/;print scalar(@-),":",scalar(@+),":",defined($-[2])?1:0,":",$-[3],":",$+[0];`],
 ['last',String.raw`"ab" =~ /(a)(z)?/;print $#-,":",$#+;`],
 ['empty',String.raw`print scalar(@-),":",scalar(@+),":",defined($&)?1:0;`],
 ['scope',String.raw`"a" =~ /(a)/;{"xb" =~ /(b)/;print $&,":",$-[0],";"}print $&,":",$-[0];`],
 ['array-reference',String.raw`my $r=\@-;"xa" =~ /(a)/;print $r->[0];"xxa" =~ /(a)/;print $r->[0];`],
 ['readonly',String.raw`"xa" =~ /(a)/;eval{$-[0]=7};print length($@)>0?1:0;`],
 ['quoted',String.raw`"xa" =~ /(a)/;print "<$&:@-:@+>";`],
 ['failed-retains',String.raw`"xa" =~ /(a)/;"b" =~ /z/;print $&,":",$-[0];`],
];
for(const [name,code] of cases)test('M37 metadata '+name,async()=>{
 const ref=reference('metadata-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(session);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
