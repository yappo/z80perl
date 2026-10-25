import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const cases=[
 ['long-masks','BEGIN {for my $mask ("\\0" x 30,"U" x 30,"x" x 30) {${^WARNING_BITS}=$mask;print length(${^WARNING_BITS}),":",unpack("H*",${^WARNING_BITS}),";";}}'],
 ['default','print defined(${^WARNING_BITS})?1:0,":",$^W;'],
 ['begin','BEGIN {${^WARNING_BITS}="\\x04"; print unpack("H*",${^WARNING_BITS});}print defined(${^WARNING_BITS})?1:0;'],
 ['runtime','${^WARNING_BITS}="abc"; print unpack("H*",${^WARNING_BITS});${^WARNING_BITS}=1;print defined(${^WARNING_BITS})?1:0;'],
 ['global','print $^W; $^W=1; print $^W; $^W=0; print $^W;'],
 ['scope','BEGIN {${^WARNING_BITS}="a";} {BEGIN {${^WARNING_BITS}="b";print unpack("H*",${^WARNING_BITS});}} BEGIN {print unpack("H*",${^WARNING_BITS});}'],
 ['caller','sub f {my @c=caller(0);print defined($c[9])?unpack("H*",$c[9]):"-";} f(); BEGIN {${^WARNING_BITS}="a";}f();{BEGIN {${^WARNING_BITS}="b";}f();}f();'],
 ['eval','BEGIN {${^WARNING_BITS}="a";}eval q{BEGIN {print unpack("H*",${^WARNING_BITS});} };print $@;'],
 ['reference','BEGIN {my $r=\\${^WARNING_BITS};$$r="x";print unpack("H*",$$r);}'],
 ['local-global','print $^W;{$^W=1;{local $^W=0;print $^W;}print $^W;}'],
 ['local-mask','${^WARNING_BITS}="a";{local ${^WARNING_BITS}="b";print unpack("H*",${^WARNING_BITS});}print unpack("H*",${^WARNING_BITS});'],
 ['braced-controls' ,'BEGIN {${^H}=1024; print $^H,":",${^H};}print "${^W}";'],
];
for(const [name,code]of cases)test('M41 warning state '+name,async()=>{
 const ref=reference(name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});
 const r=run(x);assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));
 assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
