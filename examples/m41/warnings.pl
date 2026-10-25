use warnings;

my $value;
print "warning: ", $value + 2, "\n";
{
    no warnings 'uninitialized';
    print "suppressed: ", $value + 3, "\n";
}
{
    use warnings FATAL => 'numeric';
    eval { my $text = 'oops'; print $text + 1; };
    print "caught: ", $@;
}
{
    no warnings;
    warn "explicit warn still runs\n";
}
print "done\n";
