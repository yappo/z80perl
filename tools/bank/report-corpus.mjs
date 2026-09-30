import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {compareObservable,compareMigration} from './comparison.mjs';
const paths=process.argv.slice(2);
if(!paths.length)throw Error('Provide completed corpus report paths');
const reports=paths.map(p=>({path:p,...JSON.parse(fs.readFileSync(p))}));
const attempts=reports.flatMap(report=>report.results.map(row=>{
 const comparison=compareMigration(row.source,row.actual,row.expected,row.reference);
 const reference=row.reference;
 const a={stdout:row.actual.stdout,stderr:row.actual.stderr,success:row.actual.code===0};
 const b={stdout:reference.stdout,stderr:reference.stderr,success:reference.status===0};
 const referenceComparison=reference.status!==null&&!reference.error&&row.actual.code!==null&&row.actual.fault===null
  ?compareObservable(row.source,a,b):{equal:false,exact:false,reason:null};
 const referenceClassification=reference.status===null||reference.error?'reference-incomplete':
  row.actual.code===null||row.actual.fault?'z80-incomplete':
  referenceComparison.exact?'exact':referenceComparison.equal?'reference-identity':
  reference.status!==0&&/^panic:/m.test(reference.stderr)?'reference-panic':
  a.success&&b.success?'different-output':
  !a.success&&!b.success?'both-reject-with-different-diagnostics':
  a.success?'z80-accepts-reference-rejects':'z80-rejects-reference-accepts';
 return {report:report.path,imageSha256:report.imageSha256,name:row.name,sourceSha256:row.sha256,
  migration:comparison,reference:referenceComparison,referenceClassification,tstates:row.tstates,
  termination:row.actual.termination};
}));
// A retry supersedes the result for that exact source hash, while every
// original attempt remains in the report. Callers supply reports in order.
const latest=new Map();for(const row of attempts)latest.set(row.sourceSha256,row);
const rows=[...latest.values()];
const imageCounts={};for(const row of rows)imageCounts[row.imageSha256]=(imageCounts[row.imageSha256]??0)+1;
const referenceOutcomes={};for(const row of rows)referenceOutcomes[row.referenceClassification]=(referenceOutcomes[row.referenceClassification]??0)+1;
if(process.env.BANK_REQUIRE_COMPLETE==='1'){
 const directory='docs/development/results/review-corrections-2026-09-29',cases=new Map(),oldCapacity=new Set([26,36,38,41,42,43,47,52]);
 for(const file of fs.readdirSync(directory).filter(f=>f.endsWith('-observations.json')).sort())for(const row of JSON.parse(fs.readFileSync(directory+'/'+file)))if(typeof row.source==='string'&&row.code!==undefined&&!cases.has(row.source))cases.set(row.source,row);
 const expected=new Set([...cases.values()].filter(r=>!oldCapacity.has(r.code)).map(r=>createHash('sha256').update(r.source).digest('hex')));
 const actual=new Set(rows.map(r=>r.sourceSha256));
 const missing=[...expected].filter(s=>!actual.has(s)),unexpected=[...actual].filter(s=>!expected.has(s));
 if(missing.length||unexpected.length)throw Error(`Incomplete source coverage: ${missing.length} missing, ${unexpected.length} unexpected`);
}
if(process.env.BANK_REQUIRE_IMAGE&&rows.some(r=>r.imageSha256!==process.env.BANK_REQUIRE_IMAGE))throw Error('Results contain another image');
const summary={reports:paths,count:rows.length,attemptCount:attempts.length,imageCounts,referenceOutcomes,
 migrationExact:rows.filter(r=>r.migration.exact).length,
 migrationIdentity:rows.filter(r=>r.migration.equal&&!r.migration.exact&&!r.migration.correction).length,
 migrationCorrected:rows.filter(r=>r.migration.correction).length,
 migrationUnresolved:rows.filter(r=>!r.migration.equal).length,
 referenceExact:rows.filter(r=>r.reference.exact).length,
 referenceIdentity:rows.filter(r=>r.reference.equal&&!r.reference.exact).length,
 referenceDifferentOrUnverified:rows.filter(r=>!r.reference.equal).length,rows,attempts};
fs.writeFileSync(process.env.BANK_REPORT??'build/bank/corpus-summary.json',JSON.stringify(summary,null,2)+'\n');
console.log({...summary,rows:undefined,attempts:undefined});
if(summary.migrationUnresolved)process.exitCode=1;
