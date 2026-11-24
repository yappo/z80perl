sub pages {
    foreach my $slide (@_) {
        print "$slide\n";
    }
}

pages(qw(title origin runtime));
pages(qw(section-machine machine bus wiring worker));
pages(qw(section-vm vm cpu-bug cpu-fix hello-asm hello-record));
pages(qw(section-compiler compiler parser-table table-size lookup-address));
pages(qw(table-position shared-values table-storage));
pages(qw(source key-input talk-timer));
pages(qw(hello optree runops));
pages(qw(accessor speaker method));
pages(qw(greet call lexical return));
pages(qw(why design experience verify closing));
