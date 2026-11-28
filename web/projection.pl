open(my $index, '<', 'slides.txt') or die $!;
my @slides = split ' ', scalar <$index>;
close($index);

my %example = (
    hello => 'hello', optree => 'hello', runops => 'hello',
    speaker => 'talk', method => 'talk',
    greet => 'greet', call => 'greet', lexical => 'greet', return => 'greet',
);
my %prepare = (source => 'hello', accessor => 'talk', 'section-calls' => 'greet');
my %trace = (
    optree => 'tree', runops => 'CONST,PRINT', call => 'ENTERSUB,ENTER',
    lexical => 'DECLARE,PADSV', return => 'RETURN,PRINT',
);
my %sent;
my %body;
my @view;
my $page = 0;
my $last = $#slides;

sub slide_html {
    my $name = shift;
    if ($name eq 'source') {
        return '<section class="slide talk-content" data-scene="source"><h1>このスライドも Z80Perl で動いています</h1><p class="remark">この発表では最初からずっと、右矢印を押すたびに Z80 上の Perl コードが次のスライドを選んでいます。このコードは、いま映っている見出しや本文も HTML としてブラウザに送っています。</p><p class="remark">画面下のタイマーも Z80Perl で動いています。表紙を映してからの経過時間と、いま話しているページの残り秒数を毎秒更新しています。</p><p class="clock-example">いまの経過時間 <samp id="inline-talk-time"></samp></p></section>';
    }
    open(my $in, '<', "$name.html") or die $!;
    local $/;
    my $html = <$in>;
    close($in);
    return $html;
}

# begin timer
my @clock_seconds;
foreach my $second (0 .. 59) {
    push @clock_seconds, sprintf("%02d / 20:00", $second);
}
my $minute_base = 0;
my $clock_prefix = "00:";
my $page_deadline;
sub show_clock {
    my ($elapsed, $event) = @_;
    my $second = $elapsed - $minute_base;
    if ($second < 0 || $second >= 60) {
        $elapsed = 0 if $elapsed < 0;
        my $minutes = sprintf("%d", $elapsed / 60);
        $minute_base = $minutes * 60;
        $clock_prefix = sprintf("%02d:", $minutes);
        $second = $elapsed - $minute_base;
    }
    print $event, "\t", $clock_prefix, $clock_seconds[$second], "\t", $page_deadline - $elapsed, "\n";
}
# end timer

my $preload;
read(STDIN, $preload, 1);
my $revealed = 0;
foreach my $name (@slides) {
    my $index = scalar @view;
    $revealed = 1 if $name eq 'source';
    push @view, join("\t", $index, $last, $name, $example{$name}, $prepare{$name}, $trace{$name}, $revealed);
    $body{$name} = slide_html($name) if $preload eq '*';
}
print "ready\n";
# begin timer
my $started;
# end timer
while (1) {
    my $name = $slides[$page];
    my $html = '';
    unless ($sent{$name}) {
        $html = $body{$name} || slide_html($name);
        $sent{$name} = 1;
    }
    # begin timer
    $started = time unless defined $started;
    my $elapsed = time() - $started;
    my $remaining = 1200 - $elapsed;
    my $pages_left = $last - $page + 1;
    my $budget = sprintf("%d", $remaining / $pages_left);
    if ($budget * $pages_left > $remaining) { $budget = $budget - 1; }
    $page_deadline = $elapsed + $budget;
    show_clock($elapsed, 'page-clock');
    # end timer
    print $view[$page], "\t", $html, "\n";

    while (1) {
        # begin key wait
        my $key;
        while (!read(STDIN, $key, 1)) {}
        # end key wait
        # begin timer
        if ($key eq 'T') {
            show_clock(time() - $started, 'clock');
            next;
        }
        # end timer
        if ($key eq 'P') {
            foreach my $i ($page + 1, $page + 2) {
                next if $i > $last;
                my $preview = $slides[$i];
                my $html = $body{$preview} || slide_html($preview);
                print "preview\t", $page, "\t", $i, "\t", $preview, "\t", $html, "\n";
            }
            print "preview-end\n";
            next;
        }
        if ($key eq 'J') {
            read(STDIN, my $target, 2);
            my $index = unpack('v', $target);
            $page = $index if $index <= $last;
            last;
        }
        if ($key eq '!' && $name eq 'closing') {
            read(STDIN, my $length, 2);
            read(STDIN, my $tag, 16);
            read(STDIN, my $code, unpack('v', $length));
            print "closing\t$tag\n";
            eval $code;
            die $@ if length $@;
            print "\n$tag\n";
            next;
        }
        if ($key eq '>' && $page < $last) { ++$page; }
        if ($key eq '<' && $page > 0)     { --$page; }
        last if $key eq '>' || $key eq '<';
    }
}
