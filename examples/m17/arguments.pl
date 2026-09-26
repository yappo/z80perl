sub inc { $_[0]++; }
my $n = 3;
inc($n);
print "alias: $n\n";

sub pair {
    my ($a, $b) = @_;
    if (wantarray) { return ($a, $b); }
    return $a + $b;
}
my @values = pair(7, 9);
my $sum = pair(7, 9);
print 'list: ', @values, "; scalar: $sum\n";

sub countdown {
    my $n = shift;
    if ($n > 0) { return ($n, countdown($n - 1)); }
    return ();
}
print 'recursive list: ', countdown(4), "\n";

my $callback = sub { my $x = pop; return "argument: $x\n"; };
print $callback->('Z80');
