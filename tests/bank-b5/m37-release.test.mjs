import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['global','my $s="aba";my @a=($s =~ /(.)/g);print join(":",@a);'],
 ['pos-reference','my $s="aba";my $p=\\pos($s);$$p=1;print $$p;'],
 ['replacement','my $s="aba";$s =~ s/(.)/$1$1/g;print $s;'],
 ['replacement-copy','my $s="aba";print $s =~ s/a/X/gr;'],
 ['replacement-readonly','sub f{$_[0] =~ s/a/X/}eval{f("a")};print length($@)>0?1:0;'],
 ['transliteration','my $s="aab";$s =~ tr/a-z/A-Z/s;print $s;'],
 ['split','my @a=split /([,:])/,"a,b:c";print join("|",@a);'],
 ['offset-reference','my $r=\\@-;"xa" =~ /(a)/;print $r->[0];'],
 ['array-interpolation','my @a=("x","y");{local $"=":";print "@a"}'],
])test('M37 reclaims all records after '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256});pause(f);owners(f);release(f);
});
