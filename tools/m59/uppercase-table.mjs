import {spawnSync} from 'node:child_process';
// Build-time data from the pinned Perl/Unicode implementation. The generated
// ROM is only a character map; decoding, lookup and output run on the Z80.
export const uppercaseTable=()=>caseTable('uc');
export const lowercaseTable=()=>caseTable('lc');
export const titlecaseTable=()=>caseTable('ucfirst');
function caseTable(kind){
 const p=spawnSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',String.raw`binmode STDOUT;for my$c(0..0x10ffff){next if$c>=0xd800&&$c<=0xdfff;my$s=chr$c;utf8::upgrade($s);my@u=unpack('U*',${kind}$s);next if@u==1&&$u[0]==$c;die 'wide case conversion' if@u>3;push@u,0 while@u<3;print pack('V4',$c,@u)}`],{maxBuffer:1024*1024});
 if(p.status!==0)throw Error(String(p.stderr));if(p.stdout.length%16)throw Error('Invalid case table');return{bytes:p.stdout,count:p.stdout.length/16};
}
