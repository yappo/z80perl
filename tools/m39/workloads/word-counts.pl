# Split 64 words, keep words of at least four characters, and count them.
my $text = "red blue red green blue amber red gray " x 8;
my %counts;
my $kept = 0;
for my $word (split /\s+/, $text) {
    next if length($word) < 4;
    $counts{$word}++;
    $kept++;
}
print $kept, "\n";
for my $word (sort keys %counts) { print $word, ":", $counts{$word}, "\n"; }
