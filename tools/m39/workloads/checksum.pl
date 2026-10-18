# Calculate an 8-bit rolling checksum over 64 ASCII characters.
my $text = "PerlComputerZ80!" x 4;
my $checksum = 0;
my $i = 0;
while ($i < length($text)) {
    $checksum = ($checksum * 33 + ord(substr($text, $i, 1))) & 255;
    $i++;
}
print $checksum, "\n";
