// Design evidence only: these execute the pinned Perl, not the Z80 runtime.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';

const root=path.resolve('build/m43/reference');
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
env.LC_ALL='C';
const version=spawnSync(perl,['-e','print $^V'],{env,encoding:'utf8'});
assert.equal(version.status,0);assert.equal(version.stdout,'v5.44.0');
const cases=[
  {name:'read-bytes-eof',files:{'in.bin':[65,0,255,90]},code:String.raw`
open(my $h,'<','in.bin') or die $!;
my $s='old';for (1..3) {my $n=read($h,$s,3);print defined($n)?$n:'undef',':',unpack('H*',$s),'|'}
print close($h)?1:0;`,expected:'3:4100ff|1:5a|0:|1'},
  {name:'read-offset',files:{'in.bin':[97,98]},code:String.raw`
open(my $h,'<','in.bin') or die $!;my $s='WXYZ';my $n=read($h,$s,2,1);print "$n:$s";`,expected:'2:Wab'},
  {name:'read-negative-offset',files:{'in.bin':[97,98]},code:String.raw`
open(my $h,'<','in.bin') or die $!;my $s='WXYZ';my $n=read($h,$s,2,-2);print "$n:$s";`,expected:'2:WXab'},
  {name:'missing-file',code:String.raw`
$!=0;my $ok=open(my $h,'<','absent');print defined($ok)?'defined':'undef',':',0+$!,':',ref($h);`,expected:'undef:2:GLOB'},
  {name:'readline-zero-condition',files:{'in.bin':[97,10,48]},code:String.raw`
open(my $h,'<','in.bin') or die $!;my $n=0;my $all='';while(my $s=readline($h)) {$n++;$all.=$s}print "$n:",unpack('H*',$all);`,expected:'2:610a30'},
  {name:'readline-list',files:{'in.bin':[97,10,98]},code:String.raw`
open(my $h,'<','in.bin') or die $!;my @rows=readline($h);print scalar(@rows),':',unpack('H*',$rows[0]),':',unpack('H*',$rows[1]);`,expected:'2:610a:62'},
  {name:'empty-slurp',files:{'in.bin':[]},code:String.raw`
open(my $h,'<','in.bin') or die $!;local $/=undef;for(1..2){my $s=readline($h);print defined($s)?'defined:'.length($s):'undef','|'}`,expected:'defined:0|undef|'},
  {name:'custom-separator',files:{'in.bin':[97,124,124,98,124,124,99]},code:String.raw`
open(my $h,'<','in.bin') or die $!;local $/='||';my @r=readline($h);print scalar(@r),':',join('/',@r);`,expected:'3:a||/b||/c'},
  {name:'shared-handle-close',files:{'in.bin':[97,98,99]},code:String.raw`
my $alias;{open(my $h,'<','in.bin') or die $!;$alias=$h;}my $s;read($alias,$s,1);print "$s:",tell($alias),':';my $other=$alias;close($alias);print defined(fileno($other))?1:0;`,expected:'a:1:0'},
  {name:'independent-open',files:{'in.bin':[97,98,99]},code:String.raw`
open(my $a,'<','in.bin');open(my $b,'<','in.bin');my $s;read($a,$s,2);print tell($a),':',tell($b);`,expected:'2:0'},
  {name:'append-after-seek',files:{'out.bin':[65]},outputs:['out.bin'],code:String.raw`
open(my $h,'>>','out.bin') or die $!;seek($h,0,0) or die $!;print $h 'B';close($h) or die $!;`,expected:'',expectedFiles:{'out.bin':[65,66]}},
  {name:'seek-clears-eof',files:{'in.bin':[97]},code:String.raw`
open(my $h,'<','in.bin');my $s;read($h,$s,1);print eof($h)?1:0;seek($h,0,0);print ':',eof($h)?1:0,':',tell($h);`,expected:'1:0:0'},
  {name:'seek-gap-write',outputs:['out.bin'],code:String.raw`
open(my $h,'>','out.bin') or die $!;print $h 'A';seek($h,3,0);print $h 'B';close($h) or die $!;`,expected:'',expectedFiles:{'out.bin':[65,0,0,66]}},
  {name:'stdin-bytes',stdin:[0,255,48],code:String.raw`
my $s;my $n=read(STDIN,$s,20);print "$n:",unpack('H*',$s),':',eof(STDIN)?1:0;`,expected:'3:00ff30:1'},
];

fs.mkdirSync(root,{recursive:true});
const results=[];
for(const c of cases){
  const cwd=path.join(root,c.name);fs.mkdirSync(cwd,{recursive:true});
  for(const name of new Set([...Object.keys(c.files??{}),...(c.outputs??[]),'absent'])){
    const file=path.join(cwd,name);if(fs.existsSync(file))fs.unlinkSync(file);
  }
  for(const [name,bytes] of Object.entries(c.files??{}))fs.writeFileSync(path.join(cwd,name),Uint8Array.from(bytes));
  fs.writeFileSync(path.join(cwd,'case.pl'),c.code+'\n');
  const r=spawnSync(perl,['case.pl'],{cwd,env,input:Buffer.from(c.stdin??[]),timeout:5000});
  if(r.error)throw r.error;
  const files=Object.fromEntries((c.outputs??[]).map(name=>[name,[...fs.readFileSync(path.join(cwd,name))]]));
  const actual={exitCode:r.status,signal:r.signal,stdout:r.stdout.toString(),stderr:r.stderr.toString(),files};
  const expected={exitCode:0,signal:null,stdout:c.expected,stderr:'',files:c.expectedFiles??{}};
  const equal=JSON.stringify(actual)===JSON.stringify(expected);
  results.push({name:c.name,actual,expected,equal});
}
fs.writeFileSync(path.join(root,'results.json'),JSON.stringify({reference:version.stdout,z80Execution:false,results},null,2)+'\n');
for(const r of results)assert.deepEqual(r.actual,r.expected,r.name);
console.log(`Pinned Perl ${version.stdout}: ${results.length} I/O cases matched; Z80 Perl I/O is not implemented by this probe.`);
