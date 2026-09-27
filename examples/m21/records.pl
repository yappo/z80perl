# Original integration example; this is not a CPAN module.
sub total {
    my $sum = 0;
    for my $row (@_) { $sum += $row->{score}; }
    return $sum;
}
sub labeler {
    my $prefix = shift;
    return sub { my $row = shift; return $prefix . $row->{name}; };
}
my @rows = (
    {name => 'Z80', score => 8},
    {name => 'Perl', score => 12},
    {name => 'ASM', score => 4},
    {name => 'OP', score => 8}
);
my @chosen = sort { $b->{score} <=> $a->{score} }
             grep { $_->{score} >= 8 } @rows;
my $label = labeler('item:');
my @labels = map { $label->($_) } @chosen;
print join(', ', @labels), "\n";
print 'sum=', total(@chosen), '; count=', scalar @chosen, "\n";
$chosen[0]->{score}++;
print 'shared=', $rows[1]->{score}, "\n";
