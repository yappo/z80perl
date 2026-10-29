package App::Report;
use strict;
sub summary {
    my ($settings) = @_;
    return join(" | ", $settings->title,
        "characters=" . length($settings->title),
        join("/", @{$settings->items}),
        "count=" . $settings->count);
}
1;
