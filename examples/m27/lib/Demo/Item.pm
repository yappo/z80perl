package Demo::Item;
use Demo::Accessors (
    new => 1,
    rw => [qw(name values)],
    ro => ['id'],
    wo => ['secret'],
);
1;
