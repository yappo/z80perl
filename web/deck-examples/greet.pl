sub greet {
    my $name = shift;
    return "hello, $name!\n";
}
print greet("YAPC");
