import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export function reference(name,code,modules={}){
 const cwd=path.resolve('build/m36/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [name,body] of Object.entries(modules)){const target=path.join(cwd,name);fs.mkdirSync(path.dirname(target),{recursive:true});fs.writeFileSync(target,body);}
 const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
 const r=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd,env,timeout:5000});if(r.error)throw r.error;
 return {status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString()};
}
// Tests cover priority and captures, not just boolean membership.
export const patterns=[
 ['bol-final-newline','\\n^','\n','m'],['bol-empty','^','','m'],
 ['repeat-empty-min','(a?){2,3}','a'],['repeat-retains-capture','(a|(b))*','aba'],
 ['flag-branch','a(?i)b|c','C'],['octal-byte','a\\000b','a\0b'],
// Carp diagnostic patterns adapted for matching tests, 2026-10-18. Larry Wall and Andrew Main (Zefram), Perl terms.
// https://github.com/Perl/perl5/blob/v5.44.0/dist/Carp/lib/Carp.pm
 ['carp-regexp-display',String.raw`\A\(\?\^?([a-z]*)(?:-[a-z]*)?:(.*)\)\z`,'(?^i:a.b)','s'],
 ['carp-died',String.raw`^Died at .*(, <.*?> (?:line|chunk) \d+).$`,'Died at a.pl line 1, <FH> line 12.'],
 ['exporter-import',String.raw`^[/!:]`,':DEFAULT'],['exporter-pattern',String.raw`^/(.*)/$`,'/ab.*/'],
 ['hex-byte','a\\x00b','a\0b'],['hex-brace','[\\x{41}-\\x{5A}]+','abcABC'],
 ['literal','abc','xxabczz'],['absent','abc','ab'],['empty','','abc'],
 ['choice-first','(foo|foot)','barefoot'],['choice-retry','(a|ab)c','abc'],
 ['greedy','(a*)(a*)','aaa'],['minimal','(a*?)(a*)','aaa'],
 ['nested','((ab|a)+)b','aab'],['optional','(a)?b','b'],
 ['empty-repeat','(a?)*','aaa'],['empty-choice','(|a)*b','aab'],
 ['class','([a-zA-Z_][a-zA-Z_0-9]*)','!Hello_12'],['class-negated','([^a-c]+)','abcXYZ'],
 ['class-escaped','([\\]\\-\\[]+)','[-]'],['digit','(\\d+)(\\D+)','12abc'],
 ['boundary','\\b(cat)\\b','bobcat cat!'],['nonboundary','\\B(cat)','bobcat'],
 ['end-dollar','abc$','abc\n'],['end-z','abc\\z','abc\n'],['end-Z','abc\\Z','abc\n'],
 ['multiline','^b$','a\nb\nc','m'],['dotall','a.b','a\nb','s'],
 ['ignore-case','(AbC)','abc','i'],['expanded',' a # comment\n b ','ab','x'],
 ['local-flags','(?i:ab)c','ABc'],['local-flags-end','(?i:ab)c','ABC'],
 ['flags-off','(?i)a(?-i:b)c','AbC'],['repeat-range','(a{2,4})(a*)','aaaaa'],
 ['repeat-minimal','(a{2,4}?)(a*)','aaaaa'],['repeat-exact','(ab){2}','abab'],
 ['strict-path','(?x) \\b strict \\.pmc? \\z','lib/strict.pm'],
 ['strict-case','(?x) \\b (?i:strict) \\.pmc? \\z','lib/STRICT.pmc'],
 ['warnings-category','^(NON)?FATAL$','FATAL'],['carp-number','\\A-?[0-9]+(?:\\.[0-9]*)?(?:[eE][-+]?[0-9]+)?\\z','-12.3e+4'],
 ['exporter-name','^Unable to create sub named "(.*?)::"','Unable to create sub named "A::B::"'],
 ['nul','a.b','a\0b'],['group-empty','()',''],['unmatched-group','(a)|(b)','b'],
];
export function perlString(value){return value.split('\0').map(s=>"'"+s.replace(/\\/g,'\\\\').replace(/'/g,"\\'")+"'").join('.chr(0).');}

export function patternCase(pattern,text,flags=''){
 return `my $s=${perlString(text)}; my $r=qr{${pattern}}${flags}; my @a=($s =~ $r); print scalar(@a),":";for my $x(@a){print defined($x)?"<".$x.">":"U"} print ":",($s =~ $r)?1:0;`;
}
