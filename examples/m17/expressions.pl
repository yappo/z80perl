# Both branches are parsed; only the selected operand is executed.
my $n = 0;
my $unused = 0 && ++$n;
my $fallback = undef // 'fallback';
my $zero = 0 // 99;
print "short circuit: $n, $fallback, $zero\n";

my $before = $n++;
$n += 4;
print "update: $before -> $n\n";
my $label = defined($n) && $n > 0 ? 'positive' : 'other';
print $label, ': ', ('cat' eq 'cat'), "\n";

my $i = 0;
while (($i += 1) <= 3) {
    print $i == 3 ? "last\n" : "$i\n";
}

my $callback = sub { return 'callback'; };
my $chosen = undef // $callback;
print $chosen->(), "\n";
