my @numbers = (3, 1, 4, 2);
my @doubled = map { $_ * 2 } @numbers;
my @selected = grep { $_ > 2 } @numbers;
my @ordered = sort { $a <=> $b } @numbers;
print "map:  ", join(", ", @doubled), "\n";
print "grep: ", join(", ", @selected), "\n";
print "sort: ", join(", ", @ordered), "\n";
for (grep { $_ > 2 } @numbers) { $_ += 10; }
print "shared: ", join(", ", @numbers), "\n";
$_ = "outside";
print join(", ", map { "item=" . $_ } @ordered), "\n";
print "restored: ", $_, "\n";
