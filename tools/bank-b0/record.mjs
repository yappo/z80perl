import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
import { assembleFile, symbolsOf, writeArtifacts } from '../../build/bank-b0/tools.mjs';
import { fixture, gateProbe, copyProbe, resolveProbe, measured } from './probes.mjs';
import { machineContract, abiProposal } from './contract.mjs';

const hash = value => createHash('sha256').update(value).digest('hex');
const argument = process.argv.indexOf('--output');
const output = argument < 0 ? 'build/bank-b0/results' : process.argv[argument + 1];
if (!output || fs.existsSync(output)) throw Error('Choose a new output directory; existing records are immutable');
fs.mkdirSync(output, { recursive: true });
const save = (name, value) => fs.writeFileSync(path.join(output, name), JSON.stringify(value, null, 2) + '\n');

const image = assembleFile('runtime/m20.asm'), symbols = symbolsOf(image);
assert.equal(hash(image.binary), '9fb238830e3763e9c8c8bb94adf2a8572e55d942b406f185432c8790cd03de92');
const oldMap = JSON.parse(fs.readFileSync('docs/development/results/review-corrections-2026-09-29/memory-map.json')).regions;
const codeRegions = oldMap.filter(r => ['runtime','frontend','compile-extensions','loop-code','tables','extensions','header'].includes(r.name));
const symbolMap = new Map(image.symbols.map(s => [s.name.toUpperCase(), s]));
const regionAt = address => codeRegions.filter(r => r.start <= address && address < r.end).map(r => r.name).join('|') || 'vector-or-other';
const counts = {}, fileBytes = {}, references = [];
for (const row of image.listing) {
  const source = row.source.split(';')[0].trim(), mnemonic = source.split(/\s+/)[0].toUpperCase();
  let category = 'register-or-immediate';
  if (/^(DB|DW|DEFB|DEFW|DS|DEFS)$/.test(mnemonic)) category = 'data-definition';
  else if (/^(JP|JR|CALL|DJNZ|RST)$/.test(mnemonic)) category = source.includes('(') ? 'indirect-control' : 'direct-control';
  else if (/^RET/.test(mnemonic)) category = 'return';
  else if (/^(IN|OUT|INI|IND|INIR|INDR|OUTI|OUTD|OTIR|OTDR)$/.test(mnemonic)) category = 'io';
  else if (/\((HL|DE|BC|IX|IY)(\s*[+-][^)]*)?\)/i.test(source) || /^(LDI|LDD|LDIR|LDDR|CPI|CPD|CPIR|CPDR)$/.test(mnemonic)) category = 'indirect-data';
  else if (source.includes('(')) category = 'absolute-memory-or-stack';
  else if (/^(PUSH|POP|EX|EXX)$/.test(mnemonic)) category = 'stack-or-register-exchange';
  const names = [...new Set((source.match(/[A-Za-z_][A-Za-z_0-9]*/g) ?? []).map(n => n.toUpperCase()))];
  const operands = names.filter(n => symbolMap.has(n)).map(n => {
    const s = symbolMap.get(n);
    return { name: s.name, kind: s.kind, value: s.value, currentCodeRegion: s.kind === 'label' ? regionAt(s.value) : null };
  });
  counts[category] = (counts[category] ?? 0) + 1;
  fileBytes[row.file] = (fileBytes[row.file] ?? 0) + row.bytes.length;
  references.push({ file: row.file, line: row.line, address: row.address, bytes: row.bytes.length, source, category,
    currentCodeRegion: regionAt(row.address), operands });
}
assert.equal(Object.values(counts).reduce((a,b) => a+b, 0), image.listing.length);
const residentFiles = ['runtime/shared/scalar-runtime.inc', 'runtime/shared/sv-ownership.inc',
  'build/m20/parser-readers.inc', 'runtime/m20-table-readers.inc', 'runtime/shared/packed-table-readers.inc',
  'runtime/shared/substr-alias-state.inc'];
const residentExistingBytes = residentFiles.reduce((sum, f) => sum + fileBytes[f], 0);
const groups = codeRegions.filter(r => r.name !== 'header').map(region => ({ name: region.name,
  existingBytes: region.end - region.start,
  movableBytes: image.listing.filter(r => regionAt(r.address) === region.name && !residentFiles.includes(r.file)).reduce((n,r) => n+r.bytes.length, 0) }));

const measurements = [];
const directCallRetTstates = measured(fixture('ORG 0\nDI\nLD SP,0xFFFE\ncall_site: CALL empty\nfinished: HALT\nORG 0x100\nempty: RET\nempty_end:'),'EMPTY_END').tstates;
assert.equal(directCallRetTstates,27);
measurements.push({probe:'call-empty-RET',pageBytes:4096,windows:2,inline:true,directCallRetTstates,
  ...measured(gateProbe({inline:true,empty:true}),'BANK_GATE_END')});
const inlineExample = gateProbe({inline:true,entry:0x2ff0});
writeArtifacts(inlineExample.image,path.join(output,'gate-inline'));
inlineExample.machine.run();
save('gate-inline-trace.json',{io:inlineExample.machine.io,boundaries:inlineExample.machine.boundaries,
  banks:inlineExample.bankImages.map(({page,entry,bytes})=>({page,entry,bytes:[...bytes]}))});
measurements.push({probe:'call-empty-RET',pageBytes:4096,windows:2,directCallRetTstates,
  ...measured(gateProbe({pair:true,empty:true}),'BANK_GATE_END')});
for (const pageBytes of [4096,8192]) {
  measurements.push({probe:'call-empty-RET',pageBytes,directCallRetTstates,
    ...measured(gateProbe({pageBytes,empty:true}),'BANK_GATE_END')});
  for (const nested of [false,true]) {
    const f = gateProbe({pageBytes,nested});
    measurements.push({ probe:'call-and-callee-body',pageBytes,nested,...measured(f,'BANK_GATE_END') });
    writeArtifacts(f.image, path.join(output, `gate-${pageBytes}-${nested ? 'nested' : 'single'}`));
  }
  for (const chunked of [false,true]) for (const length of [0,64,4097,8193]) {
    const f = copyProbe({pageBytes,length,chunked});
    measurements.push({probe:'disjoint-copy',pageBytes,length,chunked,sourceOffset:pageBytes-7,destOffset:pageBytes-13,...measured(f,'BANK_COPY_END')});
  }
  for (const bits of [16,32]) measurements.push({probe:'radix-directory',pageBytes,bits,...measured(resolveProbe({pageBytes,bits}),'RESOLVE_END')});
}
// Include actual callees' execution in the gate number; never present it as gate-only cost.
const prototypeResidentBytes = measurements.find(m=>m.probe==='call-empty-RET').codeBytes
  + measurements.find(m=>m.probe==='disjoint-copy' && m.chunked).codeBytes
  + measurements.find(m=>m.probe==='radix-directory').codeBytes;
const residentBudget = 256 + residentExistingBytes + prototypeResidentBytes + 4096;
assert.ok(residentBudget <= 8192);
const residentRamBytes = Object.values(abiProposal.residentRamBudget).reduce((a,b) => a+b,0);
assert.ok(residentRamBytes < 4096);
const layouts = [4096,8192].map(pageBytes => {
  const allocate = n => Math.ceil(n/pageBytes)*pageBytes;
  const code = groups.map(g=>({...g,allocatedBytes:allocate(g.movableBytes)}));
  const data = abiProposal.initialReservations.map(([name,bytes])=>({name,bytes,allocatedBytes:allocate(bytes)}));
  const simultaneousRoles = [['resident-code',8192],['resident-RAM',8192],['code',8192],
    ...['table','directory','source-PV-A','source-PV-B','output-PV','OP','SV','working-data','context','language-stack'].map(n=>[n,4096])]
    .map(([name,bytes])=>({name,neededBytes:bytes,mappedBytes:allocate(bytes)}));
  const simultaneousCpuBytes=simultaneousRoles.reduce((sum,r)=>sum+r.mappedBytes,0);
  return {pageBytes,windows:65536/pageBytes,code,codeBytesIncludingResident:8192+code.reduce((n,g)=>n+g.allocatedBytes,0),
    data,ramBytesIncludingResident:8192+data.reduce((n,g)=>n+g.allocatedBytes,0),
    simultaneousRoles,simultaneousCpuBytes,simultaneousFits:simultaneousCpuBytes<=65536,
    note:'Reservation calculation with separate physical objects; not a linked/migrated Perl binary. 8 KiB can run the workload by time-sharing views; it cannot retain all these independent views simultaneously.'};
});
save('machine-contract.json', machineContract);
save('abi-proposal.json', abiProposal);
const inventoryHeader = { binarySha256:hash(image.binary),listingRows:image.listing.length,counts,fileBytes,
  limitation:'Complete enumeration of emitted statements and named operands, not pointer-lifetime proof. B2/B4 must resolve indirect-data lifetimes, computed control targets and equ-address meanings.' };
// One emitted statement per line keeps the complete evidence reviewable in Git.
fs.writeFileSync(path.join(output,'reference-inventory.json'),JSON.stringify(inventoryHeader,null,2).slice(0,-2)
  + ',\n  "references": [\n' + references.map(r=>'    '+JSON.stringify(r)).join(',\n') + '\n  ]\n}\n');
save('measurements.json', {baselineBinarySha256:hash(image.binary),measurements,resident:{existingFiles:residentFiles,
  existingBytes:residentExistingBytes,prototypeBytes:prototypeResidentBytes,vectors:256,unimplementedAllowance:4096,
  romBudgetBytes:residentBudget,romSpareBytes:8192-residentBudget,ramBudgetBytes:residentRamBytes,ramSpareBytes:4096-residentRamBytes},layouts});
const assemblyInputs = new Set();
function collectInputs(file) {
  if (assemblyInputs.has(file)) return;
  assemblyInputs.add(file);
  for (const match of fs.readFileSync(file,'utf8').matchAll(/^\s*INCLUDE\s+"([^"]+)"/gim)) {
    collectInputs(path.posix.normalize(path.posix.join(path.posix.dirname(file),match[1])));
  }
}
collectInputs('runtime/m20.asm');
const sources = [...new Set(['package.json','package-lock.json','reference-perl.json','tools/m1/assemble.mjs',...fs.readdirSync('tools/bank-b0').map(f=>'tools/bank-b0/'+f),
  ...fs.readdirSync('tests/bank-b0').map(f=>'tests/bank-b0/'+f),...fs.readdirSync('runtime/bank-b0').map(f=>'runtime/bank-b0/'+f),
  ...assemblyInputs])].sort();
save('manifest.json',{node:process.version,baseCommit:'56ccc34',dependency:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  sourceHashes:Object.fromEntries(sources.map(f=>[f,hash(fs.readFileSync(f))])),
  artifactHashes:Object.fromEntries(fs.readdirSync(output).sort().map(f=>[f,hash(fs.readFileSync(path.join(output,f)))]))});
console.log(JSON.stringify({output,counts,residentBudget,residentRamBytes,layouts:layouts.map(({pageBytes,codeBytesIncludingResident,ramBytesIncludingResident})=>({pageBytes,codeBytesIncludingResident,ramBytesIncludingResident}))},null,2));
