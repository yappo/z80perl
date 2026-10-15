package Counter;
our $value = 3;
sub add {
    $_[0] += $_[1];
    return $_[0];
}

package main;
*counter = *Counter::value;
*add = *Counter::add{CODE};
sub forward { goto &add }

print "shared: ", forward($counter, 2), ":", $Counter::value, "\n";
{
    local *counter;
    $counter = 9;
    print "local: ", $counter, ":", $Counter::value, "\n";
}
print "restored: ", $counter, "\n";

my $stash = *Counter::{HASH};
my $code = *{$stash->{add}}{CODE};
print "slot: ", ref($code), ":", $code->($counter, 1), "\n";

my $future = \&later;
*later = sub { return 7 };
print "later: ", $future->(), "\n";
