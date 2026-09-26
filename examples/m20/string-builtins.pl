my $text = "Z80 Perl";
my $copy = $text;
my $old = substr($text, 4, 4, "Computer");
print "before: ", $copy, "\n";
print "after:  ", $text, "\n";
print "removed: ", $old, "\n";
print "length: ", length($text), "; index: ", index($text, "Computer"), "\n";
my @parts = (substr($text, 0, 3), $old, 19);
print join(" / ", @parts), "\n";
