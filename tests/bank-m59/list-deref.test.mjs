import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, metadata, source, run, s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

// Include both the value returned by the expression and the caller-visible
// side effect on an undefined scalar, array element, or hash element.
const cases = [
  ['grep-array', 'my @a=grep {1} 7,@$x; print @a;'],
  ['grep-hash-element', 'my @a=grep {1} 7,@{$h->{v}}; print @a;'],
  ['map-array-element', 'my @a=map {$_} 7,@{$list[0]}; print @a;'],
  ['foreach-array', 'for (@$x) {print $_}'],
  ['foreach-hash-element', 'for (@{$h->{v}}) {print $_}'],
  ['sub-arguments', 'sink(@$x,@{$h->{v}});'],
  ['method-arguments', 'O->sink(@$x);'],
  ['sort-input', 'my @a=sort 7,@$x; print @a;'],
  ['grep-whole-hash', 'my @a=grep {1} 7,%{$h->{v}}; print @a;'],
  ['map-whole-hash', 'my @a=map {$_} 7,%$x; print @a;'],
  ['key-expression', 'my $i=0; my @a=grep {1} 7,@{$h->{++$i}}; print $i,ref($h->{1});'],
  ['existing-array', '$x=[3,4]; my @a=grep {++$_} @$x; print @a,"/",@$x;'],
  ['ordinary-list', 'my @a=(7,@{$h->{v}}); print @a;'],
  ['ordinary-list-nonstrict', 'my @a=(7,@{$h->{v}}); print @a;', false],
  ['empty-nonstrict-grep', 'my @a=grep {1} @$x; print scalar @a;', false],
  ['conditional-first', 'my $pick=1; my @a=grep {1} @{$pick ? $x : $h->{v}};'],
  ['conditional-second', 'my $pick=0; my @a=grep {1} @{$pick ? $x : $h->{v}};'],
  ['conditional-rvalue', 'my $pick=0; my @a=grep {1} @{$pick ? $x : make_undef()};'],
  ['conditional-other-rvalue', 'my $pick=0; my @a=grep {1} @{$pick ? make_undef() : $x};'],
  ['scalar-reference', 'my $r=\\$x; my @a=grep {1} @{$$r};'],
  ['nested-scalar-reference', 'my @a=grep {1} @{$$x}; print ref($$x);'],
  ['package-scalar', 'our $g; sink(@$g); print ref($g);'],
  ['sort-block', 'my @a=sort {$a cmp $b} 7,@$x; print @a;'],
  ['reverse', 'my @a=reverse 7,@$x; print @a;'],
  ['scalar-count', 'print scalar @$x;'],
  ['wrong-hash-type', '$x=[]; my @a=map {1} %$x; print @a;'],
  ['constant-undef', 'my @a=grep {1} @{undef()}; print @a;'],
  ['computed-undef', 'my @a=grep {1} @{make_undef()}; print @a;'],
  ['wrong-type', '$x={}; my @a=grep {1} @$x; print @a;'],
  ['symbolic-name', 'our @items=(8); $x="items"; my @a=grep {1} @$x; print @a;', false],
  ['tied-element', 'my %t; tie %t,"T"; my @a=grep {1} 7,@{$t{x}}; print @a,ref($t{x});'],
  ['readonly-argument', 'sub operate {my @a=grep {1} @{$_[0]}} operate(undef);'],
  ['undef-empty-arithmetic', 'my $n=undef()+3; print $n;'],
// 2026-11-19: Reduced the Test2::Event::Ok facet expression to a standalone input. Copyright Chad Granum, Perl terms.
// https://github.com/Perl/perl5/blob/v5.44.0/cpan/Test-Simple/lib/Test2/Event/Ok.pm
  ['event-facets', 'my @extra=({tag=>"SKIP",details=>"reason"}); my %seen; $h->{v}=[grep {!$seen{defined($_->{tag})?$_->{tag}:""}->{defined($_->{details})?$_->{details}:""}++} @extra,@{$h->{v}}]; print $h->{v}[0]{tag};'],
];
for (const [name, expression, strict = true] of cases) {
  test('M59 list dereference ' + name, async () => {
    const tied = name === 'tied-element' ? 'package T; sub TIEHASH {bless {},shift} sub FETCH {print "F"; $_[0]{$_[1]}} sub STORE {print "S"; $_[0]{$_[1]}=$_[2]} package main;' : '';
    const code = tied + (strict ? 'BEGIN {$^H |= 2}' : '') + `
sub sink {print scalar @_}
sub O::sink {shift; print scalar @_}
sub make_undef {return undef}
my ($x,$h,@list); $h={};
eval { ${expression} };
print "|",$@,"|",ref($x),":",ref($h->{v}),":",ref($list[0]);`;
    const perl = reference('m59-list-deref-' + name, code);
    assert.equal(perl.status, 0, perl.stderr);
    const machine = await ExecutionSession.create(metadata, imageText, [source(code)], {maxTstates: 210000000});
    const actual = run(machine);
    assert.equal(actual.exitCode, perl.status, actual.stderr);
    assert.equal(actual.stdout, perl.stdout);
    assert.equal(actual.stderr, perl.stderr);
    assert.deepEqual(checkBankOwnership(machine.memory, s, {machineRoots:true}).problems, []);
  });
}
