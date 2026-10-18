# Process 32 orders, applying a discount and counting orders by category.
my @prices = (12,25,7,40,18,9,30,15);
my @quantities = (2,1,5,1,3,4,2,2);
my @groups = ("book","food","tool","book","food","tool","book","food");
my %counts;
my $total = 0;
for my $batch (1..4) {
    for my $j (0..7) {
        my $cost = $prices[$j] * $quantities[$j];
        if ($cost >= 50) { $cost -= 5; }
        $total += $cost;
        $counts{$groups[$j]}++;
    }
}
print $total, "\n";
for my $name (sort keys %counts) { print $name, ":", $counts{$name}, "\n"; }
