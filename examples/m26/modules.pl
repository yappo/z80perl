use Counter ();
use Answers;
my $counter = Counter->new(4);
print ref($counter), ":", $counter->next_value(), ":", answer, "\n";
print $INC{"Counter.pm"}, ":", $INC{"Answers.pm"}, "\n";
