package Counter;
sub new {
    my $class = shift;
    return bless { value => shift }, $class;
}
sub AUTOLOAD {
    my $self = shift;
    print "AUTOLOAD: ", $AUTOLOAD, "\n";
    return ++$self->{value};
}
sub isa {
    my $self = shift;
    my $role = shift;
    return $role eq "Counting" || UNIVERSAL::isa($self, $role);
}
sub DESTROY {
    print "DESTROY: ", $_[0]->{value}, "\n";
}

package main;
{
    my $counter = Counter->new(4);
    print "value: ", $counter->next_value(), "\n";
    print "Counting: ", $counter->DOES("Counting"), "\n";
    print "can next_value: ", defined($counter->can("next_value")) ? 1 : 0, "\n";
}
print "finished\n";
