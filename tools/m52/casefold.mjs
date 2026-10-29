import {spawnSync} from 'node:child_process';
// Unicode::UCD is the pinned distribution's public build-time interface.
// Runtime comparison and all table lookups execute as Z80 instructions.
export function casefoldTable(){
 const lib='build/m0/reference/perl-5.44.0/lib';
 const p=spawnSync('build/m0/reference/perl-5.44.0/perl',['-I'+lib,'-MUnicode::UCD=all_casefolds','-MJSON::PP','-e',String.raw`my$folds=all_casefolds();print JSON::PP->new->encode([map{[0+$_,map{hex}split / /,$folds->{$_}{full}]}sort{$a<=>$b}keys%$folds]);`],{maxBuffer:1024*1024});
 if(p.status!==0)throw Error(String(p.stderr));const rows=JSON.parse(p.stdout),bytes=Buffer.alloc(rows.length*16);
 rows.forEach((r,i)=>{if(r.length>4)throw Error('Case fold wider than three code points');r.forEach((n,j)=>bytes.writeUInt32LE(n,i*16+j*4));});return{bytes,count:rows.length};
}
