print 'unset=[', $missing, "]\n";
my $n = 0;
while ($n < 3) {
    my $fresh;
    print 'fresh=[', $fresh, '], ';
    my $value = $n * ($n + 1);
    if ($n == 0) { print 'zero: ', $value, "\n"; }
    elsif ($n == 1) { print 'one: ', $value, "\n"; }
    else { print 'two: ', $value, "\n"; }
    $fresh = 9;
    $total++;
    $n++;
}
if (1) { my $n = $n + 1; print 'inner=', $n, "\n"; }
print 'outer=', $n, ', total=', $total, "\n";
warn "still running\n";
print "done\n";
