// Run Perl's unmodified Config generator with the virtual target's settings.
// Upstream generator: https://github.com/Perl/perl5/blob/v5.44.0/configpm
// This describes available runtime capabilities, not a host C/XS build ABI.
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const ref=path.resolve('build/m0/reference/perl-5.44.0');
const out=path.resolve('build/m59/target-config');
fs.mkdirSync(path.join(out,'lib'),{recursive:true});
const config={PERL_CONFIG_SH:'true',PERL_REVISION:'5',PERL_VERSION:'44',PERL_SUBVERSION:'0',
 version:'5.44.0',osname:'z80perl',osvers:'',archname:'z80-perl',
 useithreads:'undef',usemultiplicity:'undef',d_fork:'undef',d_readlink:'undef',d_symlink:'undef',
 use64bitint:'define',ivtype:'z80_iv64',ivsize:'8',uvsize:'8',nvsize:'8',byteorder:'12345678',
 privlibexp:'lib',archlibexp:'lib',sitelibexp:'lib',sitearchexp:'lib',scriptdir:'',
 cc:'',ccflags:'',ccname:'',gccversion:'',libpth:'',otherlibdirs:'',ldlibpthname:'',
 dlext:'',dlsrc:'',so:'',dynamic_ext:'',static_ext:'List/Util PerlIO Time/HiRes mro',
 extensions:'List/Util PerlIO Time/HiRes mro',known_extensions:'List/Util PerlIO Time/HiRes mro',
 usevendorprefix:'undef',exe_ext:'',path_sep:':',inc_version_list:'',sig_name:'',
 default_inc_excludes_dot:'define'};
fs.writeFileSync(path.join(out,'config.sh'),Object.entries(config).map(([k,v])=>`${k}='${v}'\n`).join(''));
for(const n of ['myconfig.SH','lib/Config_git.pl']){fs.rmSync(path.join(out,n),{force:true});fs.copyFileSync(path.join(ref,n),path.join(out,n));}
const r=spawnSync(path.join(ref,'perl'),['-I'+out,'-I'+path.join(ref,'lib'),path.join(ref,'configpm'),'--no-glossary','--chdir='+out],{encoding:'utf8'});
process.stdout.write(r.stdout);process.stderr.write(r.stderr);if(r.status!==0)process.exit(r.status??1);
const sha=p=>createHash('sha256').update(fs.readFileSync(p)).digest('hex');
fs.writeFileSync(path.join(out,'manifest.json'),JSON.stringify({generator:'perl-5.44.0/configpm',generatorSha256:sha(path.join(ref,'configpm')),config,files:['config.sh','lib/Config.pm','lib/Config_heavy.pl','lib/Config_git.pl'].map(n=>({name:n,sha256:sha(path.join(out,n))}))},null,2)+'\n');
