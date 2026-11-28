sub pages {
    foreach my $slide (@_) {
        print "$slide\n";
    }
}

pages(qw(title origin runtime));
pages(qw(section-machine machine bus wiring worker));
pages(qw(section-vm vm hello-asm hello-record hello-print-bytes));
pages(qw(section-compiler compiler parser-table table-size lookup-address));
pages(qw(table-position shared-values table-storage));
pages(qw(section-demos source key-input talk-timer));
pages(qw(stdin-route stdin-read stdin-count stdin-poll));
pages(qw(hello optree runops));
pages(qw(section-calls greet call lexical return));
pages(qw(section-modules accessor speaker zpfs-overview module-load module-disk));
pages(qw(section-design why design experience cpu-bug cpu-fix verify));
pages(qw(section-ai hobby finish curiosity));
pages(qw(section-author purpose ai-challenge fundamentals compilers closing));
