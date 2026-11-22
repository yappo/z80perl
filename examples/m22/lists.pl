# Class::Accessor::Lite 0.08, Kazuho Oku (2008-2010), Perl terms. Argument/constructor examples adapted 2026-10-08.
# https://fastapi.metacpan.org/v1/source/KAZUHO/Class-Accessor-Lite-0.08/lib/Class/Accessor/Lite.pm
sub properties {
    (undef, my @properties) = @_;
    return join(':', @properties);
}
print properties('Class', 'color', 'size',), "\n";

sub record {
    my $klass = shift;
    return {
        (@_ == 1 && ref($_[0]) eq 'HASH' ? %{$_[0]} : @_),
    };
}
my $first = record('Class', value => 7,);
my $second = record('Class', {value => 9,},);
print $first->{value}, ':', $second->{value}, "\n";

my $n = 1;
my $x = 0;
for ((undef, $x) = ($n, 2,)) {
    $_ += 3;
}
print "$n:$x\n";
