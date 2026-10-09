import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {compile} from './compile-fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const accepted=[
 'print 1;\n=head1 Title\ntext\n=cut\nprint 2;',
 '=head1 Title\ntext\n=cut\nprint 2;',
 'print 1; __END__\ninvalid code',
 'print 1;\n=cut\nprint 2;',
 'print 1;\n=head1 X\n=cutmore\nprint 2;\n=cut\nprint 3;',
 'print 1;\n=head1 X\n=cut! xx\nprint 2;',
 'sub f {print 1}\n=head1 X\n=cut\nf();',
 'if(1){print 1}\n=head1 X\n=cut\nelse{print 2} print 3;',
 'my $f=sub{\n=head1 X\n=cut\nprint 1;};$f->();',
 'print q{__END__},"=head1"; # __END__\nprint 2;',
 'print 1;\n=head1 X\nunterminated pod',
 'print 1;\n=head1 X\n=cut',
 'print 1 __END__ ignored',
 'print "__END__";print 2;',
 'my %h=(__END__=>1);print $h{__END__};',
 '{\n=head1 X\n=cut\nprint 2;}print 3;',
];
const rejected=[
 '$x\n=head1 Wrong\n=cut\n;',
 'print\n=head1 Wrong\n=cut\n1;',
 'warn\n=head1 Wrong\n=cut\n1;',
 'print 1\n=head1 Title\n=cut\n;',
 'print 1;\n =head1 X\n=cut\nprint 2;',
 'print 1;\n=123\n=cut\nprint 2;',
 'print +{a=>1}\n=head1 X\n=cut\n;',
 'my $f=sub{1}\n=head1 X\n=cut\n;',
 'print (1\n=head1 X\n=cut\n);',
];
for(const [sources,ok] of [[accepted,true],[rejected,false]])for(const source of sources)test('M26 POD/END '+JSON.stringify(source.length>200?source.slice(0,100)+'...':source),()=>{
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',source],{encoding:'utf8'});
 assert.equal(ref.status===0,ok,ref.stderr);
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError===0,ok,'compiler status '+r.compileError);
 if(ok){assert.equal(r.runtimeError,0);assert.equal(r.output,ref.stdout);}
});

test('M26 POD reports lookahead allocation failure and frees all owners',()=>{
 const r=compile('=head1 Test\n=cut\n',{before:'LD HL,0\nLD (VC_NAMESPACE+4),HL\nLD (VC_NAMESPACE+6),HL',inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,7);
});

test('M26 POD retains the following diagnostic line number',()=>{
 const source='=head1 Title\ntext\n=cut\n\nwarn "message";';
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',source],{encoding:'utf8'});
 assert.equal(ref.status,0);
 const r=compile(source);assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);
 assert.equal(Buffer.from(r.f.machine.stderr).toString(),ref.stderr.replaceAll(' at -e line ', ' at case.pl line '));
});
for(const source of ['print 1;__END__\n\u00e9','=head1 Title\n\u00e9\n=cut\nprint 1;'])test('M26 retains the current ASCII input restriction',()=>{
 const r=compile(source);assert.notEqual(r.compileError,0);
});
