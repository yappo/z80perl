// The same source is executed by the pinned Perl and the Z80 runtime.
// These are acceptance inputs, not substitutes for CPAN distribution tests.
export const cases={
 basic:'use Test::More tests=>3;ok(1,"truth");is(2+3,5,"sum");like("abc",qr/b/,"match");',
 directives:`use Test::More;
ok(1, "truth");
is(2 + 3, 5, "sum");
isnt("a", "b", "different");
like("abc", qr/b/, "match");
unlike("abc", qr/z/, "no match");
cmp_ok(3, ">", 2, "comparison");
is_deeply([1, {a => 2}], [1, {a => 2}], "nested values");
SKIP: { skip "unavailable fixture", 1; }
{ local $TODO = "future fixture"; is(1, 2, "expected failure"); }
subtest "nested test" => sub { plan tests => 1; ok(1, "inner"); };
done_testing();
`,
 failure:`use Test::More tests => 2;
is("actual", "expected", "deliberate failure");
ok(1, "continues after failure");
`,
};
