my $name = "Exporter::Heavy";
my $qualified = qr/\A([A-Za-z_][A-Za-z_0-9]*)::(\w+)\z/;
if ($name =~ $qualified) {
    print "package: ", $1, " / module: ", $2, "\n";
    {
        my @parts = ("version=-12.3e+4" =~ /version=(-?\d+)(?:\.([0-9]+))?(e[+-]?\d+)?/i);
        print "parts: ", join(" | ", @parts), "\n";
    }
    print "restored: ", $1, "::", $2, "\n";
}
my $word = "perl";
print "dynamic: ", "Z80 Perl Computer" =~ /\b${word}\b/i ? "yes" : "no", "\n";
print "choice: ";
my @choice = ("abc" =~ /(a|ab)c/);
print $choice[0], "\n";
