my $start = 4;
my $next = eval 'sub { ++$start }';
print $next->(), ":", $next->(), ":", $start, "\n";

my $text = "aab";
my $count = 0;
$text =~ s/a/++$count/ge;
print $text, ":", $count, "\n";

my $values = '7 + 8';
print eval $values, "\n";
eval 'die "caught inside generated code\n"';
print $@;
