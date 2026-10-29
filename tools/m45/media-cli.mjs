import fs from 'node:fs';
import {formatMedia,inspectMedia} from './media.mjs';
const args=process.argv.slice(2);
try{
 const command=args.shift();
 if(command==='create'){
  const output=args.shift(),capacity=Number(args.shift());if(!output)throw Error('Missing output');
  const files=args.map(arg=>{const p=arg.indexOf('=');if(p<1)throw Error('Expected virtual/path=host/file');return {name:arg.slice(0,p),bytes:fs.readFileSync(arg.slice(p+1))};});
  fs.writeFileSync(output,formatMedia(files,{bytes:capacity}));
 }else if(command==='list'||command==='extract'){
  const input=args.shift();if(!input)throw Error('Missing medium');const contents=inspectMedia(fs.readFileSync(input));
  if(command==='list'){if(args.length)throw Error('Unexpected argument');console.log(JSON.stringify({...contents,files:contents.files.map(({bytes,...f})=>({...f,length:bytes.length}))},null,2));}
  else{const [name,output,...rest]=args;if(!name||!output||rest.length)throw Error('Expected virtual path and output');const file=contents.files.find(f=>f.name===name.replace(/^\/+/,''));if(!file)throw Error('File not found');fs.writeFileSync(output,file.bytes);}
 }else throw Error('Usage: media-cli.mjs create OUTPUT BYTES [VIRTUAL=HOST ...] | list IMAGE | extract IMAGE VIRTUAL OUTPUT');
}catch(error){console.error(error.message);process.exitCode=1;}
