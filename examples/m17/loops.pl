my @values = (1, 2, 3, 4);
my $item = 99;
foreach $item (@values) {
    next if $item == 2;
    $item += 10;
}
print "updated: ", @values, "\nrestored: ", $item, "\n";

my @callbacks;
for my $value (@values) {
    push @callbacks, sub { return $value; };
}
print "captured: ", $callbacks[0]->(), ",", $callbacks[2]->(), "\n";

my $n = 0;
until ($n == 4) {
    $n++;
    last if $n == 3;
    print $n;
}
print "\n";
print $_ for qw(Z80 Perl);
print "\n";
