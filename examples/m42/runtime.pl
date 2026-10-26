my $rows = [{name => "first"}, {name => "second"}];
print $rows->[1]{name}, "\n";
my @values = (10, 20, 30);
my $last = \$#values;
$$last = 1;
print join(":", @values), "\n";
srand(42);
print rand(), "\n";
$! = 2;
{
    local $! = 13;
    print 0 + $!, ":", $!, "\n";
}
print 0 + $!, ":", $!, "\n";
sub inspect_arguments {
    package DB;
    my @frame = caller(0);
    print join(":", @DB::args), "\n";
}
inspect_arguments(7, 8);
