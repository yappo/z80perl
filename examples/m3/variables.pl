# Parsed, compiled and executed by Z80 instructions.
print 'unset=[', $unknown, "]\n";
$counter++;
my $n = 5;
my $n = $n + $n;
$n++;
print 'n=', $n, ', square=', $n * $n, "\n";
my $copy = $n;
$n = 'Z80';
print $n, ', copy=', $copy, ', global=', $counter, "\n";
my $edge = (32767 + 1) / 2;
print 'wrap=', $edge, ', division=', -5 / 3, "\n";
