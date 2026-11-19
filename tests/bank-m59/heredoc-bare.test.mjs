import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const cases = [
 ['interpolation', 'my $x=7;print <<END;\nvalue $x\nEND\n'],
 ['underscore', 'print <<_END_2;\nhello\n_END_2\n'],
 ['numeric-marker', 'print <<123;\nhello\n123\n'],
 ['escaped-literal', 'my $x=7;print <<\\END;\n$x \\n\nEND\n'],
 ['multiple', 'my $x=7;print <<ONE, ":", <<TWO;\n$x\nONE\nnext\nTWO\n'],
 ['mixed-quotes', 'my $x=7;print <<ONE, <<\'TWO\';\n$x\nONE\n$x\nTWO\n'],
 ['header-comment', 'print <<END; # comment\nhello\nEND\nprint "after";'],
 ['eof', 'print <<END;\nhello\nEND'],
 ['empty-body', 'print <<END, "after";\nEND\n'],
 ['marker-prefix', 'print <<END;\nEN\nENDextra\nEND\n'],
 ['wide-marker', 'BEGIN{$^H |= 8388608;}print <<終端;\nhello\n終端\n'],
 ['source-page', 'print <<END;\n'+'x'.repeat(4200)+'\nEND\n'],
 ['eval', 'my $x=9;my $code="print <<END;\\n\\$x\\nEND\\n";eval $code;die $@ if $@;'],
 ['quoted-after-space', 'print << "END";\nhello\nEND\n'],
];
for (const [name,code] of cases) test('M59 bare heredoc '+name,async()=>{
 const p=reference('m59-bare-heredoc-'+name,code);
 assert.equal(p.status,0,'invalid diagnostic input: '+p.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 const r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);
 assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
