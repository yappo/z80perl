package Answers;
sub answer () { 42 }
sub import {
    my $package = caller;
    *{$package . "::answer"} = \&answer;
}
1;
