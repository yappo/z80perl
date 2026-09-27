# A handwritten closure example, not Class::Accessor::Lite.
sub accessor {
    my $key = shift;
    return sub {
        my $record = shift;
        $record->{$key} = shift if @_;
        return $record->{$key};
    };
}
my $get_set = accessor('count');
my $record = {count => 1};
print $get_set->($record), "\n";
$get_set->($record, 7);
print $get_set->($record), "\n";
my $other = {count => 20};
print $get_set->($other), "\n";
