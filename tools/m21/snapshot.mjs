import {createHash} from 'node:crypto';
import {sourceSnapshot,hash} from '../m7/snapshot.mjs';
export function snapshot(){
 const s=sourceSnapshot();
 for(const file of ['docs/development/results/m5/loops-observations.json','docs/development/planning/post-m12/cpan-candidates.json'])s.files[file]=hash(file);
 s.fingerprint=createHash('sha256').update(JSON.stringify({files:s.files,submodule:s.submodule})).digest('hex');
 s.note='Exact executable inputs, M21 audit pin and test corpus; includes uncommitted acceptance tools. Reference module acquired separately and hash verified.';
 return s;
}
