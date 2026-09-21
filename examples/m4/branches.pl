# The Z80 chooses branches and keeps lexical scopes separate.
$global = 10;
my $n = -3;
if ($n < 0) {
    my $global = $global + 1;
    print 'negative, inner=', $global, "\n";
    if ('0') { print 'not reached'; }
    else { $n = 7; }
}
elsif ($n == 0) { print "zero\n"; }
else { print "positive\n"; }
print 'outer=', $global, ', n=', $n, "\n";
if ($missing) { print 'not reached'; }
elsif ('00') { print "string 00 is true\n"; }
