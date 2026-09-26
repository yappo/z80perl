# Named subs run on Z80. Each recursive call owns a separate $n.
sub answer {
    return 42;
}

sub factorial {
    my $n = $depth;
    if ($n < 2) {
        return 1;
    }
    $depth--;
    return $n * factorial();
}

sub greeting {
    my $message = qq{answer: ${result}};
    return $message;
}

$result = answer();
$depth = 5;
print greeting(), "\n";
print "5! = ", factorial(), "\n";
