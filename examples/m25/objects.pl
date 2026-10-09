package Record;
sub new {
    my $class = shift;
    return bless {}, $class;
}
sub install {
    my $key = shift;
    *{"Record::" . $key} = sub {
        my $self = shift;
        $self->{$key} = shift if @_;
        return $self->{$key};
    };
}
install("name");
install("count");
sub called_from {
    return scalar caller(0);
}
package main;
my $record = Record->new();
$record->name("Z80");
$record->count(3);
print ref($record), ":", $record->name(), ":", $record->count(), "\n";
print "called from:", $record->called_from(), "\n";
