# Parse 32 status lines, collect ready names, and summarize all states.
my $text = "alpha:ready\nbeta:busy\ngamma:ready\ndelta:idle\n" x 8;
my %counts;
my @ready;
for my $line (split /\n/, $text) {
    my ($name, $state) = split /:/, $line;
    $counts{$state}++;
    if ($state eq "ready") { push @ready, $name; }
}
print scalar(@ready), ":", join(",", @ready), "\n";
for my $state (sort keys %counts) { print $state, ":", $counts{$state}, "\n"; }
