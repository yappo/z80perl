my $n = 1;
my $message = qq{count: $n};
my $copy = $message;
$n = 2;
$message = "now: ${n}";
print($copy, "\n", $message, "\n");
print q{q keeps $n}, "\n";
$_ = 'default';
my $ok = print();
print " / return=", $ok, "\n";
my $i = 0;
while ($i < 3) {
    my $line = 'step ' . $i;
    print($line, "\n");
    $i++;
}
