import fs from 'node:fs';
import {createHash} from 'node:crypto';
export {ExecutionSession,observeBank,createDisplayReader,locateCode,PerlComputer} from '../../build/bank/tools.mjs';
export const imageText=fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json','utf8'),image=JSON.parse(imageText),s=image.kernel.symbols;
export const metadata={version:1,machine:'perl-computer',abi:image.abi,imageSha256:createHash('sha256').update(imageText).digest('hex'),perl:'5.44.0'};
export const source=(code,name='case.pl')=>({name,bytes:Buffer.from(code)});
export function run(session,mode='run'){session.start(mode);while(session.status==='running')session.advance();return session.observe();}
export async function mutateSnapshot(saved,mutate){const e=JSON.parse(saved),p=JSON.parse(e.data);mutate(p);e.data=JSON.stringify(p);e.sha256=createHash('sha256').update(e.data).digest('hex');return JSON.stringify(e);}
