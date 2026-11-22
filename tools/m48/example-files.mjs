import fs from 'node:fs';
import {sampleLicenseFiles} from '../shared/distribution-notices.mjs';
export function exampleFiles(){
 return [
  ...sampleLicenseFiles(false),
  ...['Reporter','Prefix'].map(n=>({name:`lib/${n}.pm`,bytes:fs.readFileSync(`examples/m48/lib/${n}.pm`)})),
  {name:'first.txt',bytes:Buffer.from('apple\n')},
  {name:'empty.txt',bytes:Buffer.alloc(0)},
  {name:'second.txt',bytes:Buffer.from('banana\n0')},
 ];
}
