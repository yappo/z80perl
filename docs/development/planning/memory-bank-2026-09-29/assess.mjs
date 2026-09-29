// Read-only assessment of the existing runtime. No bank device is implemented.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {assembleFile,runSource,inspectResult} from '../../../../build/m20/tools.mjs';
const prior='docs/development/results/review-corrections-2026-09-29/';
const map=JSON.parse(fs.readFileSync(prior+'memory-map.json'));
const build=JSON.parse(fs.readFileSync(prior+'build-report.json'));
const image=assembleFile('runtime/m20.asm');
const hash=b=>createHash('sha256').update(b).digest('hex');
assert.equal(hash(image.binary),build.binarySha256);
const module=fs.readFileSync('build/m21/reference/Class/Accessor/Lite.pm');
const pin=JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0];
assert.equal(hash(module),pin.sourceSha256);
assert.ok(module.every(byte=>byte<128),'Original module is ASCII; toString must preserve its bytes');
const sources=[['supported-short','print 7;'],['supported-long','#'+'x'.repeat(4096)+'\nprint 7;'],['module-original',module.toString('ascii')]];
const probes=sources.map(([name,source])=>{
 const result=inspectResult(runSource(source,{image,maxTstates:2000000,traceLimit:0}));
 assert.equal(result.fault,null);
 assert.equal(result.exitCode,name==='supported-short'?0:20);
 if(name==='supported-short')assert.equal(result.stdout,'7');
 return {name,sourceBytes:Buffer.byteLength(source),sourceSha256:hash(source),input:name==='module-original'?'SHA-256 pinned original; see CPAN source pin':source,termination:result.termination,exitCode:result.exitCode,stdout:result.stdout,stderr:result.stderr,tstates:result.tstates};
});
const union=new Set(),overlaps=[];
for(const r of map.regions)for(let address=r.start;address<r.end;address++)union.add(address);
for(let i=0;i<map.regions.length;i++)for(let j=i+1;j<map.regions.length;j++){
 const a=map.regions[i],b=map.regions[j],start=Math.max(a.start,b.start),end=Math.min(a.end,b.end);
 if(start<end)overlaps.push({a:a.name,b:b.name,start,end,bytes:end-start});
}
const bytes=map.regions.reduce((sum,r)=>sum+r.end-r.start,0);
const bankableBytes=build.frontendBytes+build.compileExtensionBytes+build.loopCodeBytes+build.extensionBytes+build.tableRegionBytes;
const out={commit:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),binarySha256:hash(image.binary),dependency:build.submodule,probes,
 layout:{knownRegionBytesIfAllCoexist:bytes,addressSpace:65536,excess:bytes-65536,overlaps,unionBytes:union.size,unlistedOrUnusedBytes:65536-union.size,note:'Sum intentionally counts distinct compiler contents and runtime contents separately. Current runtime time-shares them. This is a lower bound for retaining the same regions concurrently, not a proof that all alternative representations require banks.'},
 candidate:{windowStart:0x2000,windowEnd:0x4000,pageBytes:8192,bankableBytes,minimumPagesByBytes:Math.ceil(bankableBytes/8192),fourPageSpareBeforeGateways:4*8192-bankableBytes,note:'Placement arithmetic only. Function grouping, relocation, calling convention and timing are not implemented or validated.'}};
fs.writeFileSync('build/memory-bank-assessment.json',JSON.stringify(out,null,2)+'\n');
console.log(JSON.stringify({probes:probes.map(({name,sourceBytes,exitCode})=>({name,sourceBytes,exitCode})),layout:out.layout,candidate:out.candidate},null,2));
