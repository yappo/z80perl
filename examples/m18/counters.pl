sub counter {
    my $n = 0;
    return sub {
        $n++;
        return $n;
    };
}

my $a = counter();
my $b = counter();
print $a->(), ",", $a->(), ",", $b->(), "\n";

# A copied code reference shares the same captured variable.
my $copy = $a;
$a = 0;
print $copy->(), "\n";
$copy = 0;
$b = 0;
