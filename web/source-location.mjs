// The session registers modules before run inputs. Preserve that exact order,
// rather than looking up a filename which may occur in more than one input.
function editorLine(position,bytes,parsing){
  if(position.lineDirected){
    const offset=parsing?position.position:position.sourceOffset;
    if(!Number.isInteger(offset)||offset<0||offset>bytes.length)return null;
    let line=1;for(let i=0;i<offset;i++)if(bytes[i]===10)line++;
    return line;
  }
  return Number.isInteger(position.line)&&position.line>0?position.line:null;
}
export function sourceLocation(result,sources){
  if(!result)return null;
  const parsing=result.phase===1||result.phase===2;
  const position=parsing?result.compiler:result.activeOp;
  if(!position)return null;
  const generated=result.generatedSource;
  if(generated?.unit===position.unit)return {sourceIndex:null,unit:position.unit,name:generated.name,generated,
    line:editorLine(position,new TextEncoder().encode(generated.text),parsing),kind:parsing?'解析':'実行'};
  const association=result.input.associations.find(a=>a.unitId===position.unit);
  if(!association)return null;
  const ordered=sources.map((s,index)=>({kind:s.kind??'run',index}));
  const indices=[...ordered.filter(s=>s.kind==='module'),...ordered.filter(s=>s.kind!=='module')];
  const sourceIndex=indices[association.inputIndex]?.index;
  const input=result.input.sources[association.inputIndex],source=sources[sourceIndex];
  if(!input||!source||input.name!==source.name||input.length!==source.bytes.length)return null;
  return {sourceIndex,unit:position.unit,name:input.name,
    line:editorLine(position,source.bytes,parsing),
    kind:parsing?'解析':'実行'};
}
