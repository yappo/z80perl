my $count;
BEGIN { $count = 10; print "BEGIN: $count\n"; }
UNITCHECK { print "UNITCHECK: source is ready\n"; }
CHECK { print "CHECK: compilation is complete\n"; }
INIT { print "INIT: starting execution\n"; }
END { print "END: count=$count\n"; }

$count++;
print "RUN: $count\n";
eval { die "caught error\n"; };
print $@;
print "RUN: continued\n";
