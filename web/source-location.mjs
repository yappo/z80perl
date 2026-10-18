// The session registers modules before run inputs. Preserve that exact order,
// rather than looking up a filename which may occur in more than one input.
export function sourceLocation(result,sources){
  if(!result)return null;
  const parsing=result.phase===1||result.phase===2;
  const position=parsing?result.compiler:result.activeOp;
  if(!position)return null;
  const generated=result.generatedSource;
  if(generated?.unit===position.unit)return {sourceIndex:null,unit:position.unit,name:generated.name,generated,
    line:Number.isInteger(position.line)&&position.line>0?position.line:null,kind:parsing?'解析':'実行'};
  const association=result.input.associations.find(a=>a.unitId===position.unit);
  if(!association)return null;
  const ordered=sources.map((s,index)=>({kind:s.kind??'run',index}));
  const indices=[...ordered.filter(s=>s.kind==='module'),...ordered.filter(s=>s.kind!=='module')];
  const sourceIndex=indices[association.inputIndex]?.index;
  const input=result.input.sources[association.inputIndex],source=sources[sourceIndex];
  if(!input||!source||input.name!==source.name||input.length!==source.bytes.length)return null;
  return {sourceIndex,unit:position.unit,name:input.name,
    line:Number.isInteger(position.line)&&position.line>0?position.line:null,
    kind:parsing?'解析':'実行'};
}
