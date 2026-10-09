package Counter;
our $label = "normal";
my $n = 0;
my $name = "Counter::next";
*{$name} = sub { print $label, ":", ++$n, "\n"; };
my $old = \&Counter::next;
Counter::next();
{
    local $label = "temporary";
    Counter::next();
}
*{$name} = sub { print "replacement\n"; };
Counter::next();
$old->();
