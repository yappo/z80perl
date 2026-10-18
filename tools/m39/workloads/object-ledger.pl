# Update one object through 32 method calls, then produce its report.
package Ledger;
sub new { bless { total => 0, count => 0 }, shift }
sub add {
    my ($self, $amount) = @_;
    $self->{total} += $amount;
    $self->{count}++;
    return $self->{total};
}
sub report {
    my $self = shift;
    return $self->{count} . ":" . $self->{total};
}
package main;
my $ledger = Ledger->new();
for my $amount (1..32) { $ledger->add($amount); }
print $ledger->report(), "\n";
