open(my $index, '<', 'slides.txt') or die $!;
my @slides = split ' ', scalar <$index>;
close($index);

my %example = (
    hello => 'hello', optree => 'hello', runops => 'hello',
    speaker => 'talk', method => 'talk',
    greet => 'greet', call => 'greet', lexical => 'greet', return => 'greet',
);
my %prepare = (source => 'hello', accessor => 'talk', method => 'greet');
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
        return '<section class="slide" data-scene="source"><h1>この発表には Z80Perl を使っています</h1><pre id="running-source"></pre><p class="remark">矢印キーを押すと、この Perl が次に映すスライドを決めます。見出しと本文も、Z80 からブラウザに送っています。</p><p class="remark">画面下の発表タイマーも Z80Perl で動いています。表紙を映したときの時刻を覚えておいて、今の時刻との差を毎秒、分と秒に直して表示しています。</p><p class="clock-example">いまの経過時間 <samp id="inline-talk-time"></samp></p></section>';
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
    push @clock_seconds, sprintf("%02d / 20:00\n", $second);
}
my $minute_base = 0;
my $clock_prefix = "clock\t00:";
sub show_clock {
    my $elapsed = shift;
    my $second = $elapsed - $minute_base;
    if ($second < 0 || $second >= 60) {
        $elapsed = 0 if $elapsed < 0;
        my $minutes = sprintf("%d", $elapsed / 60);
        $minute_base = $minutes * 60;
        $clock_prefix = sprintf("clock\t%02d:", $minutes);
        $second = $elapsed - $minute_base;
    }
    print $clock_prefix, $clock_seconds[$second];
}
# end timer

my $preload;
read(STDIN, $preload, 1);
foreach my $name (@slides) {
    my $index = scalar @view;
    push @view, join("\t", $index, $last, $name, $example{$name}, $prepare{$name}, $trace{$name});
    $body{$name} = slide_html($name) if $preload eq '*';
}
print "ready\n";
# begin timer
my $started;
show_clock(0);
# end timer
while (1) {
    my $name = $slides[$page];
    my $html = '';
    unless ($sent{$name}) {
        $html = $body{$name} || slide_html($name);
        $sent{$name} = 1;
    }
    print $view[$page], "\t", $html, "\n";
    # begin timer
    $started = time unless defined $started;
    # end timer

    while (1) {
        # begin key wait
        my $key;
        while (!read(STDIN, $key, 1)) {}
        # end key wait
        # begin timer
        if ($key eq 'T') {
            show_clock(time() - $started);
            next;
        }
        # end timer
        if ($key eq '>' && $page < $last) { ++$page; }
        if ($key eq '<' && $page > 0)     { --$page; }
        last if $key eq '>' || $key eq '<';
    }
}
