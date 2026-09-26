my @values = (2, 3, 5);
push @values, 7;
unshift @values, 1;
my $i = 0;
my $sum = 0;
while ($i < scalar @values) {
    $sum += $values[$i++];
}
print 'values: ', @values, "\nsum: ", $sum, "\n";
my @copy = @values;
$copy[-1] = 9;
print 'copy: ', @copy, "\n";
my ($first, $second) = @values;
print 'first two: ', $first, ',', $second, "\n";
my @words = qw{Z80 Perl arrays};
print @words, "\n";
sub counter {
    my @state = (0);
    return sub { return ++$state[0]; };
}
my $next = counter();
print 'captured array: ', $next->(), ',', $next->(), "\n";
