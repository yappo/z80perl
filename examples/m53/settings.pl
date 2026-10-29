use strict;
use utf8;
use Config::Tiny ();
use App::Settings ();
use App::Report ();
binmode STDOUT, ':encoding(UTF-8)';
my $config = Config::Tiny->read('settings.ini', 'encoding(UTF-8)');
die Config::Tiny->errstr unless $config;
my $settings = App::Settings->new(
    title => $config->{'表示'}->{'名前'},
    items => $config->{'表示'}->{'項目'},
    count => $config->{'表示'}->{'回数'},
);
print App::Report::summary($settings), "\n";
my $title = $settings->title;
$title =~ s/語/の設定/;
$settings->title($title);
$settings->count($settings->count + 1);
$config->{'表示'}->{'名前'} = $settings->title;
$config->{'表示'}->{'回数'} = $settings->count;
$config->write('result.ini', 'encoding(UTF-8)') or die $config->errstr;
my $again = Config::Tiny->read('result.ini', 'encoding(UTF-8)');
die Config::Tiny->errstr unless $again;
print $again->{'表示'}->{'名前'}, " | count=", $again->{'表示'}->{'回数'}, "\n";
print 'zero=', $again->{_}->{zero}, '; empty=', length($again->{_}->{empty}), "\n";
my $roundtrip = Config::Tiny->read_string($config->write_string);
print 'string-roundtrip=', $roundtrip->{'表示'}->{'名前'} eq $settings->title ? 1 : 0, "\n";
my $missing = Config::Tiny->read('absent.ini', 'encoding(UTF-8)');
print 'missing=', defined($missing) ? 'unexpected' : Config::Tiny->errstr, "\n";
my $bad = Config::Tiny->read_string("broken\n");
print 'syntax=', defined($bad) ? 'unexpected' : Config::Tiny->errstr, "\n";
my $escaped = Config::Tiny->read('malformed.ini', 'encoding(UTF-8)');
die Config::Tiny->errstr unless $escaped;
print 'invalid-bytes=', $escaped->{_}->{value}, "\n";
