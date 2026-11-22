import {quotemetaBoundaries} from '../m59/quotemeta-table.mjs';
import {uppercaseTable,lowercaseTable,titlecaseTable} from '../m59/uppercase-table.mjs';
import {casefoldTable} from '../m52/casefold.mjs';
import {properties} from '../m50/properties.mjs';
import {createHash} from 'node:crypto';
// UCD 17.0.0: https://www.unicode.org/Public/17.0.0/ucd/ReadMe.txt
// Copyright 2025 Unicode, Inc. See licenses/rom-sources.txt and licenses/Unicode-3.0.txt.
export function unicodeTables(firstPage){
 const data=properties(),pages=[],constants=[],tables={};let page=firstPage,total=0;
 for(const [name,bounds] of Object.entries({...data.tables,Quotemeta:quotemetaBoundaries()})){
  const bytes=Buffer.alloc(bounds.length*4);bounds.forEach((n,i)=>bytes.writeUInt32LE(n,i*4));
  const stem='U51_'+name.toUpperCase(),count=Math.ceil(bytes.length/4096);
  constants.push(`${stem}_PAGE EQU ${page}`,`${stem}_COUNT EQU ${bounds.length}`);
  tables[name]={firstPage:page,boundaries:bounds.length,bytes:bytes.length,sha256:createHash('sha256').update(bytes).digest('hex')};
  for(let i=0;i<count;i++)pages.push({id:page+i,bytes:Array.from({length:4096},(_,j)=>bytes[i*4096+j]??255)});
  page+=count;total+=bytes.length;
 }
 const fold=casefoldTable(),foldPages=Math.ceil(fold.bytes.length/4096);
 constants.push(`U52_FOLD_PAGE EQU ${page}`,`U52_FOLD_COUNT EQU ${fold.count}`);
 tables.Case_Fold={firstPage:page,records:fold.count,bytes:fold.bytes.length,sha256:createHash('sha256').update(fold.bytes).digest('hex')};
 for(let i=0;i<foldPages;i++)pages.push({id:page+i,bytes:Array.from({length:4096},(_,j)=>fold.bytes[i*4096+j]??255)});
 page+=foldPages;total+=fold.bytes.length;
 for(const[name,stem,build]of[['Uppercase','UPPER',uppercaseTable],['Lowercase','LOWER',lowercaseTable],['Titlecase','TITLE',titlecaseTable]]){
  const data=build(),count=Math.ceil(data.bytes.length/4096);
  constants.push(`U59_${stem}_PAGE EQU ${page}`,`U59_${stem}_COUNT EQU ${data.count}`);
  tables[name]={firstPage:page,records:data.count,bytes:data.bytes.length,sha256:createHash('sha256').update(data.bytes).digest('hex')};
  for(let i=0;i<count;i++)pages.push({id:page+i,bytes:Array.from({length:4096},(_,j)=>data.bytes[i*4096+j]??255)});
  page+=count;total+=data.bytes.length;
 }
 if(page>65536)throw Error('Unicode ROM overflow');
 return {constants, pages, metadata:{perl:data.perl,unicode:data.unicode,firstPage,pageCount:page-firstPage,bytes:total,tables}};
}
