package Counter;
sub new {
    my $class = shift;
    return bless { value => shift }, $class;
}
sub next_value { ++$_[0]->{value} }
1;
