package Counter {
    our $count = 0;
    sub next_value { ++$count }
}

package Labels;
our %names = (kind => "counter");

package main;
my $next = \&Counter::next_value;
print __PACKAGE__, ": ", $Labels::names{kind}, "\n";
print $next->(), ":", $next->(), "\n";
print $Counter::count, "\n";
