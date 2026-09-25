# Ten terms, using both preceding values.
my $a = 0;
my $b = 1;
my $i = 0;
my $limit = 10;
while ($i + 1 <= $limit) {
    print $a, "\n";
    my $next = $a + $b;
    $a = $b;
    $b = $next;
    $i++;
}
