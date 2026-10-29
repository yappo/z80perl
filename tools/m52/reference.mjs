import fs from 'node:fs';import path from 'node:path';import {spawnSync} from 'node:child_process';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl'),lib=path.resolve('build/m0/reference/perl-5.44.0/lib'),out=path.resolve('build/m52/reference-io');fs.mkdirSync(out,{recursive:true});
const cases={
 literal:'use utf8;my$s="あé😀";print $s=~/^(あ)(é)(😀)$/?join(":",length($1),ord($2),ord($3),$-[2],$+[2]):"no";',
 dot:'use utf8;my$s="あé😀";my@a=$s=~/./g;print scalar(@a),":",join(",",map {ord($_)} @a);',
 ranges:'use utf8;for my$s("あ","é","😀"){print $s=~/[ぁ-ん]/?1:0,$s=~/[é-ê]/?1:0,"\\n"}',
 properties:'use utf8;for my$s("あ","é","٣","\\x{3000}","\\x{301}"){print $s=~/\\w/?1:0,$s=~/\\d/?1:0,$s=~/\\s/?1:0,"\\n"}',
 latin_predicate:'my$b=chr(233);my$u=$b;utf8::upgrade($u);print $b=~/\\w/?1:0,$u=~/\\w/?1:0;',
 casefold:'use utf8;print "É"=~/é/i?1:0,"ß"=~/ss/i?1:0,"ss"=~/ß/i?1:0,"Σ"=~/ς/i?1:0;',
 positions:'use utf8;my$s="あé😀";while($s=~/./g){print pos($s),":",$-[0],":",$+[0],"\\n"}',
 substitute:'use utf8;my$s="あé😀";my$n=$s=~s/./X/g;print $n,":",$s;',
 split:'use utf8;my$s="あé😀";print join(":",map{ord($_)}split //,$s);',
 rawlatin:'open my $f,">:raw","out";print $f chr(233),chr(256);close $f;',
 utf8latin:'open my $f,">:utf8","out";print $f chr(233),chr(256);close $f;',
 encodinglatin:'open my $f,">:encoding(UTF-8)","out";print $f chr(233),chr(256);close $f;',
 utf8invalid:'open my $f,"<:utf8","in";my $s=<$f>;print length($s),":",utf8::is_utf8($s)||0,":";utf8::encode($s);print unpack("H*",$s);',
 encodinginvalid:'open my $f,"<:encoding(UTF-8)","in";my $s=<$f>;print length($s),":",utf8::is_utf8($s)||0,":";utf8::encode($s);print unpack("H*",$s);',
 utf8read:'open my $f,"<:utf8","good";my$s="";for(1..4){my$n=read($f,$s,1);print $n,":",length($s),":",ord($s),":",tell($f),"\\n";}',
 utf8fixed:'open my $f,"<:utf8","good";local $/=\\1;while(my$s=<$f>){print length($s),":",ord($s),":",tell($f),"\\n"}',
 extendedutf8:'open my $f,">:utf8","out";print $f chr(0x110000),chr(0xd800);close $f;',
 extendedencoding:'open my $f,">:encoding(UTF-8)","out";print $f chr(0x110000),chr(0xd800);close $f;',
};const rows=[];for(const[name,code]of Object.entries(cases)){fs.writeFileSync(out+'/in',Buffer.from([0x61,0xe3,0x81,0x62,0xff,10]));fs.writeFileSync(out+'/good',Buffer.from('éあ😀'));fs.rmSync(out+'/out',{force:true});const p=spawnSync(perl,['-I'+lib,'-e',code],{cwd:out});rows.push({name,code,status:p.status,stdout:p.stdout.toString(),stderr:p.stderr.toString(),file:fs.existsSync(out+'/out')?fs.readFileSync(out+'/out').toString('hex'):null});}fs.writeFileSync('build/m52/reference-io.json',JSON.stringify(rows,null,2));console.log(rows);
