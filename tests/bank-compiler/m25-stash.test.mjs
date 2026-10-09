import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from './compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

// gv.c:S_parse_gv_stash_name / Perl_gv_stashpvn and pp.c:pp_bless,
// compared with the pinned 5.44.0 executable. Each case has a fresh machine.
const sources=[
 "print ref(bless {},\"*A\"),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"*main::A\"),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"*0\"),\"|\",ref(bless {},\"0\");",
 "package A;package main;print ref(bless {},\"main::A\");",
 "package main::A;print __PACKAGE__;package main;print ref(bless {},\"A\");",
 "print ref(bless {},\"main::A\"),\"|\",ref(bless {},\"A\"),\"|\",ref(bless {},\"::A\");",
 "print ref(bless {},\"::A\"),\"|\",ref(bless {},\"main::A\");",
 "print ref(bless {},\"main::A::B\"),\"|\",ref(bless {},\"A\"),\"|\",ref(bless {},\"A::B\");",
 "print ref(bless {},\"main::A\"),\"|\",ref(bless {},\"A::B\");",
 "print ref(bless {},\"main::main::A\"),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"A::\"),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"main\"),\"|\",ref(bless {},\"::\"),\"|\",ref(bless {},\"main::\");",
 "print ref(bless {},\"main::A\");package A;",
 "print ref(bless {},\"main::A\");$A::x;",
 "print ref(bless {},\"main::A\");sub A::f{}",
 "print ref(bless {},\"main::A\");if(0){A->f();}",
 "print ref(bless {},\"main::A\");if(0){\"A\"->f();}",
 "print ref(bless {},\"main::A\");my $s=\"A\";",
 "package A::B;package main;print ref(bless {},\"A\"),\"|\",ref(bless {},\"main::A::B\");",
 "package A;package main::A;print __PACKAGE__;package main;print ref(bless {},\"::A\");",
 "package ::A;package A;print __PACKAGE__;print ref(bless {},\"main::A\");",
 "package A::B;package main::A;print __PACKAGE__;package main::A::B;print __PACKAGE__;",
 "my $o=bless {},\"main::A\";my $p=bless [],\"A\";print ref($o),\"|\",ref($p);bless $o,\"::A\";print \"|\",ref($o);",
 "print ref(bless {},\"Foo'Bar\"),\"|\",ref(bless {},\"Foo::Bar\"),\"|\",ref(bless {},\"Foo\");",
 "print ref(bless {},\"'A\"),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"A::::B\"),\"|\",ref(bless {},\"A::\"),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"::::A\"),\"|\",ref(bless {},\"::\"),\"|\",ref(bless {},\"main::\");",
 "print ref(bless {},\"A:B\"),\"|\",ref(bless {},\"A:\"),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"A::main\"),\"|\",ref(bless {},\"A\");",
 "my $n=substr(\"xxmain::Ayy\",2,7);print ref(bless {},$n),\"|\",ref(bless {},\"A\");",
 "print ref(bless {},\"main::A\");if(0){$A::x;}",
 "print ref(bless {},\"main::A\");if(0){my $c=\\&A::f;}",
 "*{\"A::f\"}=sub{print ref($_[0]);};my $o=bless {},\"main::A\";$o->f();",
 "*{\"main::A::f\"}=sub{print ref($_[0]);};my $o=bless {},\"A\";$o->f();",
 "package main::A;sub f{print ref($_[0]),\"|\",scalar caller;}package A;my $o=bless {}; $o->f();",
 "package A;{package main::A;print __PACKAGE__;}print __PACKAGE__;package main;print __PACKAGE__;",
 "my $o=bless {},\"main::A\";print ref($o),\"|\",$o,\"|$o|\";",
 "print ref(bless { },\"main::CORE\"),\"|\",ref(bless { },\"CORE\");",
 "print ref(bless { },\"main::CORE::GLOBAL\"),\"|\",ref(bless { },\"CORE::GLOBAL\");",
 "print ref(bless { },\"main::DB\"),\"|\",ref(bless { },\"DB\");",
 "print ref(bless { },\"main::DynaLoader\"),\"|\",ref(bless { },\"DynaLoader\");",
 "print ref(bless { },\"main::Exporter\"),\"|\",ref(bless { },\"Exporter\");",
 "print ref(bless { },\"main::IO::File\"),\"|\",ref(bless { },\"IO::File\");",
 "print ref(bless { },\"main::IO::Handle\"),\"|\",ref(bless { },\"IO::Handle\");",
 "print ref(bless { },\"main::IO::Seekable\"),\"|\",ref(bless { },\"IO::Seekable\");",
 "print ref(bless { },\"main::Internals\"),\"|\",ref(bless { },\"Internals\");",
 "print ref(bless { },\"main::PerlIO::Layer\"),\"|\",ref(bless { },\"PerlIO::Layer\");",
 "print ref(bless { },\"main::Regexp\"),\"|\",ref(bless { },\"Regexp\");",
 "print ref(bless { },\"main::Tie::Hash::NamedCapture\"),\"|\",ref(bless { },\"Tie::Hash::NamedCapture\");",
 "print ref(bless { },\"main::UNIVERSAL\"),\"|\",ref(bless { },\"UNIVERSAL\");",
 "print ref(bless { },\"main::builtin\"),\"|\",ref(bless { },\"builtin\");",
 "print ref(bless { },\"main::constant\"),\"|\",ref(bless { },\"constant\");",
 "print ref(bless { },\"main::mro\"),\"|\",ref(bless { },\"mro\");",
 "print ref(bless { },\"main::re\"),\"|\",ref(bless { },\"re\");",
 "print ref(bless { },\"main::utf8\"),\"|\",ref(bless { },\"utf8\");",
 "print ref(bless { },\"main::version\"),\"|\",ref(bless { },\"version\");"
];
const normalize=x=>x.replaceAll(/0x[0-9a-f]+/g,'IDENTITY');
for(const source of sources)test('M25 shared package name: '+source,()=>{
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);
 assert.equal(normalize(r.output),normalize(perl(source)));
});

test('M25 package name crosses a physical page and remains shared',()=>{
 const source='my $n="A";while(length($n)<4097){$n=$n.$n;}$n=substr($n,0,4097);my $o=bless {},"main::".$n;print ref(bless {},$n) eq ref($o),":",length(ref($o));';
 const r=compile(source,{maxTstates:1_000_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
