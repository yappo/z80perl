package Prefix;
my $prefix = <DATA>;
$prefix =~ s/\n$//;
sub value { $prefix }
1;
__DATA__
row
