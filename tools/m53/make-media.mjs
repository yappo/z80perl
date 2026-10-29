import fs from 'node:fs';
import {formatMedia} from '../m45/media.mjs';
import {exampleFiles} from './example-files.mjs';
fs.mkdirSync('build/m53',{recursive:true});
fs.writeFileSync('build/m53/input.media',formatMedia(exampleFiles(),{bytes:1048576}));
console.log('build/m53/input.media');
