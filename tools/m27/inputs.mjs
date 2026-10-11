import fs from 'node:fs';
export const moduleNames=['Demo/Accessors.pm','Demo/Item.pm','Demo/Other.pm'];
export const modules=()=>moduleNames.map(name=>({name:'lib/'+name,kind:'module',bytes:fs.readFileSync('examples/m27/lib/'+name)}));
export const program=fs.readFileSync('examples/m27/accessors.pl','utf8');
export const sources=code=>[{name:'case.pl',bytes:Buffer.from(code)},...modules()];
