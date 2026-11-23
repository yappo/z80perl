sub pages {
    foreach my $slide (@_) {
        print "$slide\n";
    }
}

pages(qw(title origin runtime machine));
pages(qw(vm compiler grammar source));
pages(qw(hello optree runops));
pages(qw(accessor speaker method));
pages(qw(greet call lexical return));
pages(qw(why design experience verify closing));
