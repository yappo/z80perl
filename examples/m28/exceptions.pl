$mode = "normal";
sub divide {
    local $mode = "working";
    return $_[0] / $_[1];
}

for my $divisor (2, 0, 4) {
    my $value = eval { divide(12, $divisor) };
    if ($@) {
        print "caught: ", $@;
    } else {
        print "value: ", $value, "\n";
    }
}
print "mode: ", $mode, "\n";

my $error = bless { message => "invalid record" }, "Demo::Error";
eval { die $error };
print "exception: ", ref($@), ": ", $@->{message}, "\n";
warn "execution continued\n";
