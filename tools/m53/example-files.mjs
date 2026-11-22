import fs from 'node:fs';
import {sampleLicenseFiles} from '../shared/distribution-notices.mjs';
import {createHash} from 'node:crypto';
export function exampleFiles(){
 const names=['Config/Tiny.pm','Class/Accessor/Lite.pm','App/Settings.pm','App/Report.pm'];
 const files=names.map(name=>({name:'lib/'+name,bytes:fs.readFileSync('examples/m53/lib/'+name)}));
 const digest=createHash('sha256').update(files[0].bytes).digest('hex');
 if(digest!=='d4d9293855a91b436198b1f6dacd26d73d5e6d6f2c342ca21bf4ab6488d37496')throw Error('Config::Tiny original changed');
 if(createHash('sha256').update(files[1].bytes).digest('hex')!=='75483b63aa55ff6ee416106b7a9c5147c636e07b0d2b846fd7eec11d862342c1')throw Error('Class::Accessor::Lite original changed');
 files.push({name:'lib/strict.pm',bytes:fs.readFileSync('examples/m40/lib/strict.pm')},{name:'lib/utf8.pm',bytes:fs.readFileSync('examples/m51/lib/utf8.pm')},{name:'settings.ini',bytes:fs.readFileSync('examples/m53/settings.ini')},{name:'malformed.ini',bytes:Buffer.concat([Buffer.from('value=bad'),Buffer.from([255,10])])});
 return [...sampleLicenseFiles(), ...files];
}
