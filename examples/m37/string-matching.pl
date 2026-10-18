my $text = "red=12; blue=7; green=34";
while ($text =~ /([a-z]+)=([0-9]+)/g) {
    print $1, ":", $2, " at ", $-[0], "..", $+[0], " pos=", pos($text), "\n";
}
my $masked = $text =~ s/([0-9]+)/<$1>/gr;
print "copy: ", $masked, "\n";
print "original: ", $text, "\n";
my @fields = split /;\s*/, $text;
{
    local $" = " | ";
    print "fields: @fields\n";
}
my $letters = "aaabbbbcc";
my $count = ($letters =~ tr/a-z/A-Z/s);
print "translated: ", $letters, " (", $count, ")\n";
