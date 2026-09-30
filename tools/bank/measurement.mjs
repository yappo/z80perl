// Attach read-only host instrumentation. No Z80 register, mapping or RAM writes.
export function instrumentMachine(machine,image) {
 const s=image.kernel.symbols, memory=machine.memory;
 const section=image.kernel.sections.find(s=>s.codeSymbols.BUF_TRANSFER_MAP_DEST!==undefined);
 if(!section)throw Error('Buffer transfer symbols missing');
 const start=section.codeSymbols.BUF_TRANSFER_MAP_DEST,fill=section.codeSymbols.BUF_FILL_BYTES,end=section.codeSymbols.BUF_COMPARE_BYTES;
 const ram=memory.profile.ranges.find(r=>r.kind==='ram'&&r.first===0).count;
 const free=()=>memory.peekPhysical(14,s.MM_FREE_COUNT&4095,2).reduce((n,b,i)=>n+b*256**i,0);
 const counts={bufferCopyBytes:0,bufferFillBytes:0,minimumFreePages:ram-17};
 let initialized=false;
 const write=memory.write.bind(memory);
 memory.write=(address,value)=>{
  write(address,value);
  if(address===s.MM_FREE_COUNT+1){
   const n=free();if(n===ram-17)initialized=true;
   if(initialized)counts.minimumFreePages=Math.min(counts.minimumFreePages,n);
  }
  if(address>=0x7000&&address<0x8000){
   const pc=machine.cpu.getState().registers.pc,p=memory.locate(pc);
   const local=section.origin+(p.page-section.firstPage)*4096+p.offset;
   if(local>=start&&local<end){if(local>=fill)counts.bufferFillBytes++;else counts.bufferCopyBytes++;}
  }
 };
 return {counts,sample:()=>({...counts,peakDynamicRamBytes:(ram-17-counts.minimumFreePages)*4096,
  tstates:machine.cpu.getState().tstates,bankWrites:machine.bankWrites,memoryWriteBytes:machine.memoryWrites,ioReads:machine.ioReads,cpuStack:65534-machine.minSp,freePages:free()})};
}
