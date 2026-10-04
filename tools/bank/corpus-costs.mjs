import {createHash} from 'node:crypto';

// Historical costs affect scheduling only; expected results and sources stay intact.
export function corpusCosts(cases,summary) {
 const hash=s=>createHash('sha256').update(s).digest('hex');
 const expected=new Map(cases.map(c=>[hash(c.source),c.source]));
 if(expected.size!==cases.length||summary.count!==cases.length||summary.rows?.length!==cases.length)throw Error('Cost report coverage mismatch');
 const result=new Map();
 for(const row of summary.rows){
  const source=expected.get(row.sourceSha256);
  if(source===undefined||result.has(source)||!Number.isSafeInteger(row.tstates)||row.tstates<1)throw Error('Invalid cost report row');
  result.set(source,row.tstates);
 }
 return result;
}
