package Counter;
our $VERSION = 3;
sub new { my $class = shift; return bless { value => shift }, $class; }
sub value { return $_[0]->{value}; }
sub next_value { return ++$_[0]->{value}; }

package DoubleCounter;
our @ISA = ('Counter');
sub next_value { my $self = shift; return 2 * $self->SUPER::next_value(); }

package main;
my $counter = DoubleCounter->new(4);
print ref($counter), ':', $counter->next_value(), ':', $counter->value(), "\n";
print $counter->isa('Counter'), ':', $counter->isa('HASH'), "\n";
my $read = $counter->can('value');
print ref($read), ':', $counter->$read(), "\n";
print Counter->VERSION(2), "\n";
{ local @DoubleCounter::ISA = (); print DoubleCounter->can('new') ? 1 : 0, "\n"; }
print DoubleCounter->can('new') ? 1 : 0, "\n";
