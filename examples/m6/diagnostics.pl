my $n = 0;
while ($n < 3) {
    if ($n == 0) { print "start\n"; }
    elsif ($n == 1) { warn 'count: ', $n, "\n"; }
    else { warn 'last iteration'; }
    $n++;
}
print 'continued: ', $n, "\n";
