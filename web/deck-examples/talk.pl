package Talk;
use Class::Accessor::Lite
    (new => 1, rw => [qw(speaker)]);

my $talk = Talk->new;
$talk->speaker('Yappo');
print $talk->speaker, "\n";
