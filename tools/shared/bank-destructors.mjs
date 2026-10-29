// ABI 43: read the Z80-owned chain of suspended release operations.
// The host observes these pages; it never executes destructor semantics.
const u16=(b,p=0)=>b[p]|b[p+1]<<8;
export function inspectDestructors(memory,symbols){
 if(symbols.DT35_ROOT===undefined)return [];
 let state=memory.peekCpu(symbols.DT35_ROOT,128);const result=[],seen=new Set();
 while(u16(state)){
  const page=u16(state);if(seen.has(page))throw Error('Destructor snapshot cycle');seen.add(page);
  const saved=memory.peekPhysical(page,0,4096);
  const read=(address,length)=>{
   const offset=address>=0xe000&&address<0xe800?address-0xe000:
    address>=0xe800&&address<0xec00?address-0xe800+0xc00:
    address>=0xef00&&address<0xf000?address-0xef00+0x800:
    address>=0xf500&&address<0xf600?address-0xf500+0x900:-1;
   if(offset<0)throw Error('Address outside destructor snapshot');return saved.slice(offset,offset+length);
  };
  result.push({page,state,read});state=saved.slice(0xa00,0xa80);
 }
 return result;
}
