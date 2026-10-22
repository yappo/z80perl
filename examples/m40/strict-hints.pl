use strict;

my $value = 7;
print "declared: ", $value, "\n";
{
    no strict "refs";
    my $name = "main::shared";
    $$name = 12;
}
print "shared: ", $main::shared, "\n";

eval q{$missing = 1;};
print "caught: ", $@;

BEGIN { $^H{demo} = "outer"; }
sub show_hint {
    my @frame = caller(0);
    print "hint: ", $frame[10]->{demo}, "\n";
}
{
    BEGIN { $^H{demo} = "inner"; }
    show_hint();
}
show_hint();
