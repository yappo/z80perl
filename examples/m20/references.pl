my $data = { values => [1, 2], title => 'Z80 Perl' };
my $shared = $data;
$shared->{values}->[0] = 9;
print $data->{title}, ': ', @{$data->{values}}, "\n";
print ref($data), ' -> ', ref($data->{values}), "\n";
my @a = (3);
my $saved = \$a[0];
@a = (7);
print 'retained: ', $$saved, '; current: ', $a[0], "\n";
{
    my $cycle = [];
    $cycle->[0] = $cycle;
    print 'cycle: ', ref($cycle->[0]), "\n";
    $cycle->[0] = undef;
}
