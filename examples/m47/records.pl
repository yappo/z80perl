open(my $out, '>', 'records.txt') or die $!;
my $old = select($out);
while (my $line = <STDIN>) {
    print $., ':', $line;
}
select($old);
close($out);
open(my $in, '<', 'records.txt') or die $!;
my @rows = <$in>;
print 'rows=', scalar(@rows), "\n", @rows;
print STDERR "finished\n";
