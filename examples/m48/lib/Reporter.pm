package Reporter;
use Prefix ();
sub format {
    my ($file, $number, $line) = @_;
    return Prefix::value() . ":" . $file . ":" . $number . ":" . $line;
}
1;
