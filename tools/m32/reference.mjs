import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export function reference(name,code){
 const cwd=path.resolve('build/m32/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
 const r=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd,env,timeout:5000});if(r.error)throw r.error;return {status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString(),stdoutBytes:[...r.stdout]};
}
export const cases=[
 ['integer-bases','print 0xAB,":",0b101,":",0o77,":",077,":",2_000,":",0x1_ff;'],
 ['escapes','print ord("\\a"),":",ord("\\b"),":",ord("\\e"),":",ord("\\f"),":",ord("\\cA"),":",ord("\\077"),":",ord("\\x41"),":",ord("\\x{42}"),":",ord("\\o{103}");'],
 ['escapes-qq','print qq{a\\0b\\x41\\cZ};'],
 ['ord-chr','my $a=1;print $a,ord(chr(255)),ord(""),ord(42);'],
 ['default-ord','$_="A";print ord;$_=66;print chr;'],
 ['bit-integers','my $a=18;print $a&7,":",$a|5,":",$a^6;'],
 ['bit-precedence','my $a=3;print 1|2&4,":",1+2<<2,":",8>>1+1,":",$a&1==1;'],
 ['bit-string','my $a="ab\\0";my $b="BC";print unpack("H*",$a&$b),":",unpack("H*",$a|$b),":",unpack("H*",$a^$b),":",unpack("H*",~$a);'],
 ['bit-compound','my $a=12;$a&=10;$a|=1;$a^=3;$a<<=2;$a>>=1;print $a;my $s="A";$s|="B";print $s;'],
 ['shift-negative','my $a=16;print $a<<-1,":",$a>>-1;'],
 ['compound-once','my @a=(3,4);my $i=0;$a[$i++]|=8;print @a,":",$i;'],
 ['vec-read','my $s="AB";print vec($s,0,1),vec($s,1,2),vec($s,1,4),":",vec($s,0,8),":",vec($s,0,16),":",vec($s,9,8),":",vec($s,-1,8);'],
 ['vec-write','my $s="";vec($s,3,1)=1;vec($s,1,4)=10;vec($s,2,8)=65;print unpack("H*",$s);'],
 ['vec-word','my $s="";vec($s,1,16)=0x1234;print unpack("H*",$s);'],
 ['vec-compound','my $s="A";vec($s,0,8)|=2;vec($s,0,8)++;print $s;'],
 ['vec-alias','sub f{$_[0]=66}my $s="A";f(vec($s,0,8));print $s;my $r=\\vec($s,0,8);$$r=67;print $s,ref($r);'],
 ['vec-substr','my $s="abc";vec(substr($s,1,1),0,8)=66;print $s;'],
 ['vec-retained','my $s="A";my $r=\\vec($s,2,8);$s="BCDE";$$r=70;print $s;'],
 ['vec-undef','my $s;print vec($s,0,8),defined($s)?1:0;vec($s,0,8)=65;print $s;'],
 ['vec-element','my @a;vec($a[2],0,8)=65;print $a[2],scalar @a;'],
 ['sprintf-basic','print sprintf("%d:%i:%u:%o:%x:%X:%b:%c:%s:%%",-12,12,234,65,255,255,5,65,"abc");'],
 ['sprintf-flags','print sprintf("%+6.3d:%#08x:%#o:%-5s:%.2s",12,255,9,"a","xyz");'],
 ['sprintf-star','print sprintf("%*.*s:%0*d:%.*d",-5,2,"abc",5,-12,3,7);'],
 ['sprintf-empty','print sprintf("%.0d:%#.0o:%.0s:%.*d",0,0,"abc",-1,3);'],
 ['sprintf-nul','my $x="a\\0b";print unpack("H*",sprintf("%s:%c",$x,0));'],
 ['pack-numeric','print unpack("H*",pack("cCsnvS",-2,255,-3,0x1234,0x1234,4));'],
 ['pack-strings','print unpack("H*",pack("a4 A4 Z4 Z* a0", "a","b","c","d","e"));'],
 ['pack-bitstrings','print unpack("H*",pack("H3 h3 B3 b3","123","123","101","101"));'],
 ['pack-position','print unpack("H*",pack(q{C2 X C @6 C x2},65,66,67,68));'],
 ['pack-star','print unpack("H*",pack("C*",1,2,3));print unpack("H*",pack("H*","abcdef"));'],
 ['pack-comment','print unpack("H*",pack("C #skip\\n C",65,66));'],
 ['unpack-numeric','print join(":",unpack("cCnvsS",pack("cCnvsS",-2,123,2345,3456,-7,8)));'],
 ['unpack-strings','print join(":",unpack("a2 A3 Z* C","ab x ab\\0Z"));'],
 ['unpack-bitstrings','print join(":",unpack("H3 h3 B3 b3","ABCDEF"));'],
 ['unpack-position','print join(":",unpack(q{C X C @3 C x1 C},"ABCDEF"));'],
 ['unpack-short','print join(":",unpack("n3","ABC"));print defined(scalar unpack("n","A"))?1:0;print scalar unpack("C*","AB");'],
 ['unpack-empty-string','my @a=unpack("a0H0","");print scalar @a,":",join("x",@a);'],
 ['sprintf-readonly','sub f{$_[0]=3}f(sprintf("%s","a"));'],
 ['pack-readonly','sub f{$_[0]=3}f(pack("C",65));'],
 ['unpack-mutable','sub f{$_[0]=3;print $_[0]}f(unpack("C","A"));'],
 ['parser-stack-name-cache','my $aa=1;my $bb=2;my $cc=3;my $dd=4;print $aa,$bb,$cc,$dd,ord(chr(65));my @x=(1..3);print $aa,$bb,$cc,$dd,@x;'],
];
cases.push(
 ['unpack-trim','print length(unpack("A*","a\\t\\n\\r\\f\\0 "));'],
 ['vec-post-values','my $s="A";print vec($s,0,8)++,":",--vec($s,0,8),":",$s;'],
 ['vec-constant-alias','sub f{$_[0]=66}f(vec("A",0,8));'],
 ['pack-missing','print unpack("H*",pack("C3",1));'],
 ['pack-empty','print length(pack("")),":",length(pack("C0",3));'],
 ['string-bit-empty','print length(""&"a"),":",unpack("H*",""|"a"),":",unpack("H*",""^"a");'],
 ['format-byte-preserve','print unpack("H*",sprintf("a\\0%s","b\\0c"));'],
 ['range-in-byte-args','my @a=unpack("C*",pack("C*",1..5));print @a;my $i=0;while(++$i<4){print (($i==1)..($i==2));}'],
);
cases.push(
 ['raw-bytes','print pack("C*",0,1,127,128,255),chr(255),~"a";'],
 ['vec-page','my $s="A" x 4097;vec($s,4095,8)=66;vec($s,4096,8)=67;print length($s),substr($s,4094,3);'],
 ['format-page','my $s="A" x 4097;print length(sprintf("<%s>",$s)),":",length(pack("a*",$s)),":",length(unpack("a*",$s));'],
 ['format-padding-page','my $s=sprintf("%4100s","x");print length($s),substr($s,4098,2);'],
 ['bit-page','my $a="A" x 4097;my $b="B" x 4096;my $s=$a|$b;print length($s),substr($s,4095,2);'],
 ['pack-template-page','my $s=(" " x 4095)."C";print pack($s,65);'],
 ['vec-rollback-eval','my $s="A";eval{vec($s,0,8)=66;die "x\\n"};print $s,$@;'],
);
cases.push(
 ['pack-hex-punctuation','my $s="Az_{}!?";print unpack("H*",pack("H*",$s));'],
 ['template-whitespace','my $t="C\\tC\\nC\\fC\\rC";print unpack("H*",pack($t,1,2,3,4,5));'],
);
