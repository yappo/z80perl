use Demo::Item ();
use Demo::Other ();

my $item = Demo::Item->new(id => 7, name => 'first');
my $other = Demo::Other->new({name => 'other'});
$item->name('updated');
$item->values(2, 4, 6);
$item->secret('hidden');
print ref($item), ':', $item->id, ':', $item->name, ':', join(',', @{$item->values}), "\n";
print ref($other), ':', $other->name, ':', $item->{secret}, "\n";
print $INC{'Demo/Accessors.pm'}, "\n";
