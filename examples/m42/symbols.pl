BEGIN {
    $Example::{answer} = \42;
    $Example::{next_value} = sub { $_[0] + 1 };
}
my $row = { answer => Example::answer() };
print ${$row}{answer}, ":", Example::next_value(41), "\n";
my %cache;
my $entry = ($cache{result} ||= {});
$entry->{value} = 7;
print $cache{result}{value}, "\n";
