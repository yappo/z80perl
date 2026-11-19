import test from'node:test';import assert from'node:assert/strict';import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of [
 ['empty-spaced',`my$x="before" . << 'END';
END
print $x,"after";`],
 ['tab',`print <<\t"END";
body
END
`],
 ['comment',`print <<'END'; # the following newline starts the body
hello
END
print "after";`],
 ['long',"print <<'END';\n"+"x".repeat(4097)+"\nEND\n"],
 ['long-marker',"print <<'"+"M".repeat(300)+"';\nbody\n"+"M".repeat(300)+"\n"],
 ['literal',`print <<'END';
a\\b $x "q"
END
print "after";`],
 ['double',`my$x=7;print <<"END";
value $x\\n
END
print "after";`],
 ['multiple',`print <<'A',":",<<"B";
one
A
two
B
print "after";`],
 ['repeated',`my$x=<<'A';
one
A
my$y=<<'B';
two
B
print $x,$y;`],
 ['method',`sub f {print $_[0]}f(<<"END");
hello
END
print "done";`],
 ['partial',`print <<'END';
EN
ENDextra
END
`],
 ['eof',`print <<'END';
foo
END`],
])test('M59 heredoc '+name,async()=>{const p=reference('m59-heredoc-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
