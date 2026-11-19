import {spawnSync} from 'node:child_process';
// Immutable Unicode boundaries, extracted at build time from the pinned Perl.
export function quotemetaBoundaries(){
 const p=spawnSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',String.raw`my $last=0;for my$c(0..0x110000){my$s=chr$c;utf8::upgrade($s);my$q=quotemeta$s;my$v=length($q)>length($s)?1:0;if($v!=$last){print "$c\n";$last=$v}}`],{maxBuffer:1024*1024});
 if(p.status!==0)throw Error(String(p.stderr));
 const result=p.stdout.toString().trim().split('\n').map(Number);
 if(result.some((n,i)=>!Number.isInteger(n)||n<0||(i&&n<=result[i-1])))throw Error('Invalid quotemeta boundaries');
 return result;
}
