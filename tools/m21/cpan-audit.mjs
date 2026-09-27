import fs from 'node:fs';
import assert from 'node:assert/strict';
import {hash} from '../m7/snapshot.mjs';
import {runSource,inspectResult} from '../../build/m20/tools.mjs';
import {reference} from './reference.mjs';
const pin=JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0];
const original='build/m21/reference/Class/Accessor/Lite.pm';
assert.equal(pin.version,'0.08');assert.equal(hash(original),pin.sourceSha256);
const bytes=fs.readFileSync(original),report={module:pin.name,version:pin.version,sourceUrl:pin.sourceUrl,sha256:hash(original),sourceBytes:bytes.length,bytesBeforeEnd:bytes.indexOf('__END__'),moduleCases:[],probes:[]};
const moduleCases=[
 ['rw-and-array-value',`package Demo;use Class::Accessor::Lite (new=>1,rw=>['n']);package main;my $a=Demo->new(n=>1);print $a->n,"\\n";$a->n(7);print $a->n,"\\n";$a->n(2,3);print join(':',@{$a->n}),"\\n";`, '1\n7\n2:3\n'],
 ['hash-constructor-ro-wo',`package Demo;use Class::Accessor::Lite (new=>1,ro=>['r'],wo=>['w']);package main;my $a=Demo->new({r=>8});print $a->r,"\\n";$a->w(9);print $a->{w},"\\n";`,'8\n9\n'],
 ['ro-error',`package Demo;use Class::Accessor::Lite (new=>1,ro=>['r']);package main;my $a=Demo->new(r=>1);$a->r(2);`,null,'cannot access'],
 ['wo-error',`package Demo;use Class::Accessor::Lite (new=>1,wo=>['w']);package main;my $a=Demo->new(w=>1);$a->w;`,null,'cannot alter'],
 ['import-error',`package Demo;use Class::Accessor::Lite (rw=>1);`,null,'should be an arrayref'],
 ['manual-install',`package Demo;use Class::Accessor::Lite ();Class::Accessor::Lite->mk_new_and_accessors('n');package main;my $a=Demo->new(n=>5);print $a->n,"\\n";`,'5\n']
];
for(const [name,source,stdout,error] of moduleCases){
 const r=reference(source,{module:true});
 if(error){assert.notEqual(r.status,0);assert.equal(r.stdout,'');assert.ok(r.stderr.includes(error));}
 else assert.deepEqual(r,{status:0,stdout,stderr:''});
 report.moduleCases.push({name,source,...r,engine:'native Perl 5.44.0; original module unmodified'});
}
// Independent minimal probes isolate features; none is presented as the module running.
const probes=[
 ['package','package Demo;$n=1;package main;print $Demo::n;'],
 ['our','our $n=3;print $n;'],
 ['local','$n=1;{local $n=2;print $n;}print $n;'],
 ['named-code-reference','sub f {3}my $f=\\&f;print $f->();'],
 ['caller','sub f {scalar caller(0)}print f();'],
 ['typeglob','my $n="f";*{$n}=sub {3};print f();'],
 ['bless-and-method','package Demo;sub n {$_[0]->{n}}package main;my $x=bless {n=>4},"Demo";print $x->n();'],
 ['shift-dereference','sub f {my $n="x";shift->{$n}=7}my $h={};f($h);print $h->{x};'],
 ['array-argument-reference','sub f {shift->{x}=\\@_}my $h={};f($h,2,3);print @{$h->{x}};'],
 ['undef-list-target','sub f {(undef,my @p)=@_;print @p}f(1,2,3);'],
 ['conditional-list-and-trailing-comma','my @a=(1,2);my $h={(@a==2 ? (x=>3) : (x=>4)),};print $h->{x};'],
 ['conditional-list','my @a=(1,2);my @b=(@a==2 ? (3,4) : (5,6));print @b;'],
 ['hash-trailing-comma','my $h={x=>3,};print $h->{x};'],
 ['bless-only','my $x=bless({},"Demo");print ref($x);'],
 ['hash-flatten','my $a={x=>3};my $b={%{$a}};print $b->{x};'],
 ['code-in-hash-call','my %f=(rw=>sub {shift()+1});print $f{rw}->(2);'],
 ['sort-keys','my %h=(b=>1,a=>2);print sort keys %h;'],
 ['use-strict','use strict;my $n=3;print $n;'],
 ['no-strict','no strict "refs";print "ok";'],
 ['require','require Class::Accessor::Lite;print "loaded";'],
 ['end-marker','print "ok";\n__END__\nnot perl\n'],
 ['pod','print "ok";\n=head1 EXAMPLE\nnot perl\n=cut\nprint "!";']
];
for(const [name,source] of probes){
 const native=reference(source,{module:true});assert.equal(native.status,0,name+': valid fixed Perl');
 const o=inspectResult(runSource(source));assert.equal(o.fault,null,name);
 report.probes.push({name,source,native,z80:{stdout:o.stdout,stderr:o.stderr,exitCode:o.exitCode,termination:o.termination,opCount:o.opCount,traceCount:o.traceCount},matches:o.termination==='normal'&&o.stdout===native.stdout&&o.stderr===native.stderr});
}
const full=inspectResult(runSource(bytes));assert.equal(full.fault,null);assert.notEqual(full.exitCode,0);
report.originalOnZ80={unmodified:true,sourceBytes:bytes.length,stdout:full.stdout,stderr:full.stderr,exitCode:full.exitCode,termination:full.termination,traceCount:full.traceCount};
report.limitations=['Native module smoke cases only; not the distribution test suite.','Probe matches describe only those inputs, not complete support for the feature.','The unmodified module does not run on Z80.','strict and warnings remain a later phase.'];
fs.writeFileSync('build/m21/cpan-audit.json',JSON.stringify(report,null,2)+'\n');
console.log(`CPAN: ${report.moduleCases.length} native cases; ${report.probes.filter(p=>p.matches).length}/${report.probes.length} isolated probes match on Z80; original exit ${full.exitCode}`);
