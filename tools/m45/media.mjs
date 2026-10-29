// Offline medium preparation/inspection only. Runtime path resolution and all
// updates execute in Z80 assembly; the storage device never imports this file.
export const BLOCK=512,DATA=496;
const enc=new TextEncoder(),dec=new TextDecoder();
export function formatMedia(files=[],{bytes=1024*1024,directories=[]}={}){
 if(!Number.isSafeInteger(bytes)||bytes<1024||bytes>0xffffffff)throw Error('Invalid medium capacity');
 const medium=new Uint8Array(bytes),v=new DataView(medium.buffer),total=Math.floor(bytes/BLOCK);
 medium.set(enc.encode('ZPFS'));medium[4]=1;medium[5]=9;v.setUint32(8,total,true);v.setUint32(16,1,true);
 let next=2;const nodes=new Map([['',{id:1,type:2}]]);medium[512]=2;v.setUint32(512+8,1,true);
 const allocate=()=>{if(next>=total)throw Error('Medium capacity exceeded');return next++;};
 function components(name){if(typeof name!=='string'||name.includes('\0'))throw Error('Invalid path');const out=[];for(const part of name.split('/')){if(part===''||part==='.')continue;if(part==='..'){out.pop();continue;}if(enc.encode(part).length>255)throw Error('Component too long');out.push(part);}return out;}
 function inode(parts,type){let key='',parent=1;for(let i=0;i<parts.length;i++){
  const part=parts[i];key+=(key?'/':'')+part;let n=nodes.get(key);const wanted=i===parts.length-1?type:2;
  if(n&&n.type!==wanted)throw Error('File/directory collision');
  if(!n){const id=allocate(),at=id*BLOCK,name=enc.encode(part);medium[at]=wanted;v.setUint32(at+4,v.getUint32(parent*BLOCK+12,true),true);v.setUint32(at+8,parent,true);v.setUint32(parent*BLOCK+12,id,true);v.setUint16(at+24,name.length,true);medium.set(name,at+32);n={id,type:wanted};nodes.set(key,n);}parent=n.id;
 }return parent;}
 for(const name of directories)inode(components(name),2);
 const seen=new Set();
 for(const {name,bytes:content} of files){const parts=components(name),key=parts.join('/');if(!parts.length||seen.has(key)||!(content instanceof Uint8Array))throw Error('Invalid or duplicate file');seen.add(key);const id=inode(parts,1);let prior=0;
  for(let offset=0;offset<content.length;offset+=DATA){const block=allocate(),at=block*BLOCK;medium[at]=3;v.setUint32(at+8,id,true);if(prior)v.setUint32(prior*BLOCK+4,block,true);else v.setUint32(id*BLOCK+12,block,true);medium.set(content.subarray(offset,offset+DATA),at+16);prior=block;}
  v.setUint32(id*BLOCK+16,content.length,true);
 }
 v.setUint32(12,next<total?next:0,true);for(let block=next;block<total;block++)v.setUint32(block*BLOCK+4,block+1<total?block+1:0,true);
 return medium;
}
export function inspectMedia(bytes){
 if(!(bytes instanceof Uint8Array)||bytes.length<1024)throw Error('Invalid medium');
 const v=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),total=v.getUint32(8,true),visited=new Set([0]),files=[],directories=[];
 if(dec.decode(bytes.subarray(0,4))!=='ZPFS'||bytes[4]!==1||bytes[5]!==9||total!==Math.floor(bytes.length/512)||v.getUint32(16,true)!==1)throw Error('Invalid medium header');
 const word=(id,offset)=>v.getUint32(id*BLOCK+offset,true);
 function claim(id){if(!id||id>=total||visited.has(id))throw Error('Invalid or repeated media block '+id);visited.add(id);return id*BLOCK;}
 function node(id,parent,name){const at=claim(id),type=bytes[at],len=v.getUint16(at+24,true);if(len>255||word(id,8)!==parent||![1,2].includes(type))throw Error('Invalid inode');const component=dec.decode(bytes.subarray(at+32,at+32+len)),path=name+(name&&component?'/':'')+component;
  if(type===2){directories.push(path);let child=word(id,12);while(child){node(child,id,path);child=word(child,4);}}
  else{const length=word(id,16),out=new Uint8Array(length);let block=word(id,12),pos=0;while(block){const at=claim(block);if(bytes[at]!==3||word(block,8)!==id)throw Error('Invalid data owner');const count=Math.min(DATA,Math.max(0,length-pos));out.set(bytes.subarray(at+16,at+16+count),pos);pos+=count;block=word(block,4);}if(pos!==length)throw Error('Truncated data chain');files.push({name:path,bytes:out,inode:id});}
 }
 node(1,1,'');let free=0,block=v.getUint32(12,true);while(block){const at=claim(block);if(bytes[at]!==0)throw Error('Invalid free block');free++;block=word(block,4);}
 if(visited.size!==total)throw Error('Unreachable media blocks');return {files,directories,free,total};
}
