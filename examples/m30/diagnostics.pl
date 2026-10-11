sub report {
    my @where = caller(0);
    print $where[3], " from ", $where[1], ":", $where[2], "\n";
}
$SIG{__WARN__} = sub { print "warning: ", $_[0] };
report();
{
    local $SIG{__WARN__} = sub { print "temporary warning: ", $_[0] };
    warn "inside\n";
}
warn "outside\n";
$SIG{__DIE__} = sub { print "exception: ", $_[0] };
eval { die "caught\n" };
print "after eval: ", $@;
print __FILE__, ":", __LINE__, "\n";
