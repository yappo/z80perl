my %counts = (Perl => 2, Z80 => 3, missing => undef);
for my $key (keys %counts) {
    $counts{$key}++;
}
print "Perl=", $counts{Perl}, "; Z80=", $counts{Z80}, "\n";
print "present=", exists $counts{missing}, "; defined=", defined $counts{missing}, "\n";
sub increment { $_[0]++; }
increment($counts{new});
print "new=", $counts{new}, "; entries=", scalar %counts, "\n";
my $saved;
for my $value ($counts{Perl}) {
    $saved = sub { return $value; };
}
delete $counts{Perl};
print "after delete: exists=[", exists $counts{Perl}, "]; captured=", $saved->(), "\n";
