use Reporter ();
@ARGV = ("first.txt", "empty.txt", "second.txt");
open(my $out, ">", "result.txt");
while (<>) {
    print $out Reporter::format($ARGV, $., $_);
}
close($out);
open(my $in, "<", "result.txt");
while (my $line = <$in>) { print $line; }
close($in);
print "\n", scalar(<DATA>);
__DATA__
completed
