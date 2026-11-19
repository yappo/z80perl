import fs from 'node:fs';
import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const context=fs.readFileSync('build/m0/reference/perl-5.44.0/lib/Test2/API/Context.pm','utf8').split('\n').slice(80,101).join('\n');
const cases=[
 ['bare','print "@";'],
 ['punctuation','print "@ @! @? @. @, @( @) @/ @= @& @% @# @;";'],
 ['escaped-dollar',String.raw`print "Based on \$@ it does not look like an exception";`],
 ['escaped-at',String.raw`my@a=(7);print "\@a:@a";`],
 ['newline','print "first@\nsecond";'],
 ['qq','print qq{first@ next};'],
 ['literal',String.raw`print q{\$@};`],
 ['heredoc',String.raw`print <<"  END";
Based on \$@ it does not look like an exception
  END
`],
 ['heredoc-original','my$frame=["p","f",1,"s"];my$mess="m";'+context+'\n'],
 ['arrays','my@a=(1,2);sub f {print "@_:@a:@!"}f(3,4);'],
 ['unicode','BEGIN{$^H|=8388608;}my@あ=(3,4);print "@あ:@ !";'],
 ['unicode-literal','BEGIN{$^H|=8388608;}my$s="@。";print length($s),":",ord(substr($s,1));'],
 ['regex','for my$s ("@ ","@@","@-","+"){print $s=~/@ /?1:0,$s=~/@+/?1:0,$s=~/@-/?1:0,$s=~/[@+]/?1:0,";";}'],
 ['regex-array','my@a=("@","b");print "@ b"=~/@a/?1:0;'],
 ['replacement','my$s="x";$s=~s/x/@!/;print $s;'],
 ['quoted-meta',String.raw`print "\Q@ !\E";`],
];
for(const[name,code]of cases)test('M59 literal at '+name,async()=>{
 const p=reference('m59-quote-at-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
