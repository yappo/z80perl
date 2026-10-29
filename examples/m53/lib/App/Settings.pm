package App::Settings;
use strict;
use Class::Accessor::Lite (
    new => 1,
    rw => [qw(title items count)],
);
1;
