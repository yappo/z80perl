sub label { return "item" . $_[0]; }
my @items = (1..5);
my %names;
for (my $i=0; $i<3; $i++) {
    $names{$i} = label $i;
}
print join(",", @items[4,1,0]), "\n";
print join(",", @names{2,0}), "\n";
my $n = 0;
do { $n++; } while $n < 2;
my $caption = do { my $count = scalar @items; "count=" . $count };
print $caption, ":", $n, "\n";
print "-" x 8, "\n";
print join(",", ("a","b") x 2), "\n";
my $fallback;
$fallback //= "ready";
print $fallback, "\n";
