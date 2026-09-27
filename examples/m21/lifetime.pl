sub round {
    my $offset = shift;
    my $callback = sub { my $row = shift; return $row->{n} + $offset; };
    my @rows = ({n => 3}, {n => 1}, {n => 2});
    my @values = map { $callback->($_) } grep { $_->{n} > 1 } @rows;
    my @sorted = sort {$a <=> $b} @values;
    return join(':', @sorted);
}
my $i = 0;
while ($i < 10) {
    my $result = round(5);
    print $result, "\n" if $i == 9;
    $i++;
}
