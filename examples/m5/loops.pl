# Z80 re-evaluates conditions and initializes block variables on every lap.
my $n = 0;
while ($n < 3) {
    my $fresh;
    print 'n=', $n, ', fresh=[', $fresh, '], ';
    $fresh++;
    if ($n == 0) { print 'zero'; }
    elsif ($n == 1) { print 'one'; }
    else { print 'two'; }
    $total++;
    print "\n";
    $n++;
}
print 'total=', $total, ', n=', $n, "\n";
