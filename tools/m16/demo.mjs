import fs from 'node:fs';
import {execute,observations} from './observe.mjs';
// Source bytes go to the Z80 compiler. This tool only verifies and records output.
for(const [id,file,expected] of [
 ['loops','examples/m16/loops.pl',{stdout:'updated: 1121314\nrestored: 99\ncaptured: 11,13\n12\nZ80Perl\n',stderr:'',exitCode:0,termination:'normal'}],
 ['arguments','examples/m16/arguments.pl',{stdout:'alias: 4\nlist: 79; scalar: 16\nrecursive list: 4321\nargument: Z80\n',stderr:'',exitCode:0,termination:'normal'}],
 ['arrays','examples/m16/arrays.pl',{stdout:'values: 12357\nsum: 18\ncopy: 12359\nfirst two: 1,2\nZ80Perlarrays\ncaptured array: 1,2\n',stderr:'',exitCode:0,termination:'normal'}],
 ['expressions','examples/m16/expressions.pl',{stdout:'short circuit: 0, fallback, 0\nupdate: 0 -> 5\npositive: 1\n1\n2\nlast\ncallback\n',stderr:'',exitCode:0,termination:'normal'}],
 ['counters','examples/m16/counters.pl',{stdout:'1,2,1\n3\n',stderr:'',exitCode:0,termination:'normal'}],
 ['closure-lifetime','examples/m16/closure-lifetime.pl',{stdout:'count: 1\ncount: 2\ncount: 3\nhoge\n',stderr:'',exitCode:0,termination:'normal'}],
 ['subroutines','examples/m16/subroutines.pl',{stdout:'answer: 42\n5! = 120\n',stderr:'',exitCode:0,termination:'normal'}],
 ['fibonacci','examples/m16/fibonacci.pl',{stdout:'0\n1\n1\n2\n3\n5\n8\n13\n21\n34\n',stderr:'',exitCode:0,termination:'normal'}],
 ['strings','examples/m16/strings.pl',{stdout:'count: 1\nnow: 2\nq keeps $n\ndefault / return=1\nstep 0\nstep 1\nstep 2\n',stderr:'',exitCode:0,termination:'normal'}],
 ['core','examples/m7/core.pl',{stdout:'unset=[]\nfresh=[], zero: 0\nfresh=[], one: 2\nfresh=[], two: 6\ninner=4\nouter=3, total=3\ndone\n',stderr:'still running\n',exitCode:0,termination:'normal'}],
 ['finale','examples/m6/finale.pl',{stdout:'',stderr:'hello at case.pl line 1.\n',exitCode:35,termination:'abnormal'}],
]){
 const {o}=execute(id,fs.readFileSync(file),{expected,full:true});
 console.log(id+':');process.stdout.write(o.stdout);process.stderr.write(o.stderr);
 console.log(`${o.termination}; exit ${o.exitCode}; ${o.tstates} T-states`);
}
fs.writeFileSync('build/m16/demo-result.json',JSON.stringify({runtime:'M16 ABI 16',cases:observations},null,2)+'\n');
