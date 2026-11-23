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
        return '<section class="slide" data-scene="source"><h1>この発表には Z80Perl を使っています</h1><pre id="running-source"></pre><p class="remark">矢印キーを押すと、この Perl が次に映すスライドを決めます。見出しと本文も、Z80 からブラウザに送っています。</p></section>';
    }
    open(my $in, '<', "$name.html") or die $!;
    local $/;
    my $html = <$in>;
    close($in);
    return $html;
}

my $preload;
read(STDIN, $preload, 1);
foreach my $name (@slides) {
    my $index = scalar @view;
    push @view, join("\t", $index, $last, $name, $example{$name}, $prepare{$name}, $trace{$name});
    $body{$name} = slide_html($name) if $preload eq '*';
}
print "ready\n";
while (1) {
    my $name = $slides[$page];
    my $html = '';
    unless ($sent{$name}) {
        $html = $body{$name} || slide_html($name);
        $sent{$name} = 1;
    }
    print $view[$page], "\t", $html, "\n";

    # begin key wait
    my $key;
    while (!read(STDIN, $key, 1)) {}
    # end key wait
    if ($key eq '>' && $page < $last) { ++$page; }
    if ($key eq '<' && $page > 0)     { --$page; }
}
