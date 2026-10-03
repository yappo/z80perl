// Independent assessment inputs, fixed before changing compiler/runtime paths.
// This module generates test data only. It never participates in execution.
export function tenfoldAssessmentCases(){
 const cases=[];
 const add=(name,category,source)=>cases.push({name,category,source});
 for(const n of [1,8,64]){
  const variables=Array.from({length:n},(_,i)=>`my $v${i}=${i+1};`).join('');
  add(`variables-${n}`,'variables',variables+'print '+Array.from({length:n},(_,i)=>`$v${i}`).join('+')+';');
 }
 for(const n of [1,32,256]){
  add(`loop-${n}`,'loops',`my $i=0;my $s=0;while($i<${n}){$s+=$i;$i++;}print $s;`);
  add(`closure-${n}`,'closures',`my $n=0;my $c=sub {++$n;};my $i=0;while($i<${n}){$c->();$i++;}print $n;`);
 }
 for(const n of [3,16,40])add(`recursion-${n}`,'calls',`sub sum {my $n=shift;if($n==0){return 0;}return $n+sum($n-1);}print sum(${n});`);
 for(const n of [7,64,129]){
  const values=Array.from({length:n},(_,i)=>i%17).join(',');
  add(`array-${n}`,'arrays',`my @a=(${values});my $s=0;foreach my $x(@a){$s+=$x;}print $s,':',scalar @a;`);
  add(`map-grep-${n}`,'lists',`my @a=(${values});my @b=map {$_+3} grep {$_>4} @a;print join(',',@b);`);
  add(`hash-${n}`,'hashes',`my %h;my $i=0;while($i<${n}){$h{"k$i"}=$i;$i++;}my $s=0;foreach my $v(values %h){$s+=$v;}print $s,':',scalar keys %h;`);
 }
 for(const n of [31,255,4095,4096,4097,65537])add(`string-${n}`,'strings',`my $s='${'x'.repeat(n)}';substr($s,1,2,'YZ');print length($s),':',substr($s,0,4);`);
 for(const n of [0,1,2,7,64,129]){
  const ascending=Array.from({length:n},(_,i)=>i);
  let seed=0x12345;
  const random=ascending.map(()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed%251;});
  const patterns={ascending,descending:ascending.toReversed(),duplicates:ascending.map(i=>i%5),random,runs:ascending.map(i=>Math.floor(i/8)%2?i:Math.min(n-1,Math.floor(i/8)*8+7)-i%8)};
  for(const [pattern,values] of Object.entries(patterns))add(`sort-${pattern}-${n}`,'sort',`my @a=(${values.join(',')});print join(',',sort {$a<=>$b} @a);`);
 }
 for(const comparator of ['my $x=$a;$x<=>$b','$b<=>$a','$a cmp $b','$b cmp $a'])add(`sort-comparator-${cases.length}`,'sort',`my @a=(11,2,11,9,2,10,1);print join(',',sort {${comparator}} @a);`);
 add('nested-substr-alias','aliases',`sub change {$_[0]='XYZ';}my $s='abcdef';change(substr(substr($s,1,4),1,2));print $s;`);
 add('scope-and-capture','closures',`my $x=10;my $c;{my $x=20;$c=sub {++$x;};}print $c->(),':',$c->(),':',$x;`);
 return cases;
}
