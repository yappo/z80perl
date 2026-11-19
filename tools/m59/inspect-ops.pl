# Investigate the pinned reference implementation only. This does not
# compile inputs for, or supply results to, the Z80 runtime.
use strict;
use B ();
use Test::More ();
our (%count,%example,%seen);
sub B::OP::inventory {
 my($op)=@_;my$n=$op->name;$count{$n}++;$example{$n}{$main::current}=1;
}
our $current;
sub walk {
 my($name)=@_;
 return if $seen{$name}++;
 no strict 'refs';
 for my$k(keys %{$name}){
  next if $k eq 'main::' || $k eq 'B::';
  if($k =~ /::$/){walk($name eq 'main::'?$k:$name.$k);next;}
  my$c=*{$name.$k}{CODE} or next;
  my$b=B::svref_2object($c);next unless $b->isa('B::CV');
  my$r=$b->ROOT;next unless $$r;
  $current=$name.$k;B::walkoptree($r,'inventory');
 }
}
walk('main::');
for my$n(sort keys %count){print $n,"\t",$count{$n},"\t",join(',',(sort keys %{$example{$n}})[0..0]),"\n";}
