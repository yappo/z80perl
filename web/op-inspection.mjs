// Read only the OP under the pointer. All reads use physical RAM and do not
// change the selected bank, advance the CPU, invoke magic, or retain an SV.
import {createDisplayReader, numericValue, u16, u32} from '../tools/shared/bank-observation.mjs';
import {opName} from './op-name.mjs';

const limit = 6;
const decoder = new TextDecoder();
const words = s => new Set(s.split(' '));
const binary = words('ADD SUBTRACT MULTIPLY DIVIDE CONCAT EQ NE LT LE GT GE NCMP SEQ SNE SLT SLE SGT SGE SCMP BIT_AND BIT_OR BIT_XOR LEFT_SHIFT RIGHT_SHIFT XOR');
const unary = words('POSITIVE NEGATE NOT DEFINED DUP LENGTH REF REFGEN RV2SV RV2AV RV2HV REQUIRE COND_EXPR SELECT AND OR DOR APOP COMPLEMENT ORD CHR POS REGCOMP ENTEREVAL FILETEST TIED UC LC UCFIRST QUOTEMETA PHASE');
const counted = words('INTERPOLATE BLESS INDEX RINDEX SUBSTR SPLIT OPEN CLOSE READ SEEK TELL EOF BINMODE READLINE SELECT_IO FILENO EXIT RAND SRAND');
const marked = words('LIST RETURN ENTERSUB CALLREF METHOD STRING_JOIN ANONAV ANONHV APUSH SPRINTF PACK PRINT_FILE REVERSE CHOP CHOMP');
const elements = words('AELEM HELEM EXISTS DELETE');
const refElements = words('AELEM_REF HELEM_REF EXISTS_REF DELETE_REF');
const bindings = words('PADSV GVSV DECLARE SASSIGN LVALUE AV AVREF ALAST AELEM HV HVREF HELEM KEYS VALUES EXISTS DELETE');
const kindNames = ['undef','整数','文字列','サブルーチン','配列','配列要素','ハッシュ','ハッシュ要素','参照','部分文字列','レキシカル変数の格納領域','型グロブ','正規表現','正規表現の捕捉','照合位置','整数','符号なし整数','浮動小数点数','コンパイル時の設定','コンパイル時の設定値','警告設定','配列の末尾の添字','エラー番号','呼び出し引数','ファイルハンドル','行番号','入力レコード区切り','出力の自動フラッシュ','終了状態','インタプリタの状態'];

function readOp(view, id) {
  const b = view.record('O32', id)?.bytes;
  return b && {id, kind:u16(b), flags:u16(b,2), child:u32(b,8), sibling:u32(b,12), operand:u32(b,16), aux:u32(b,24), slot:u32(b,28)};
}

function rowAt(view, vectorId, index, width) {
  const v = view.vector(vectorId, index);
  if (!v || v.width !== width || index >= v.length) return null;
  return Uint8Array.from(v.rows[index - Math.min(index,v.length-v.rows.length)]);
}

function bufferText(view, id, utf8=true) {
  const b = view.buffer(id,0,120);
  if (!b) return '（読み取り不可）';
  return (utf8 ? decoder.decode(b.bytes) : String.fromCharCode(...b.bytes)) + (b.truncated ? '…' : '');
}

function valueText(view, id, depth=0) {
  if (!id) return 'undef';
  const b = view.record('V32', id)?.bytes;
  if (!b) return '（値を読み取れません）';
  const tag = b[0], payload = u32(b,8);
  if (tag === 0) return 'undef';
  if (tag === 1) return b[1]&1 ? '""（偽）' : String((u16(b,8)<<16)>>16) + (b[1]&2 ? 'E0' : '');
  if (tag >= 15 && tag <= 17) return numericValue(b).text + (b[1]&2 ? 'E0' : '');
  if (tag === 2) {
    const length = u32(b,16);
    if (!length) return '""';
    const count = Math.min(length,120);
    const pv = view.buffer(payload,u32(b,12),count);
    if (!pv || pv.bytes.length !== count) return '（文字列を読み取れません）';
    // Ignore an incomplete UTF-8 character at the preview boundary.
    const str = b[3]&2 ? new TextDecoder().decode(pv.bytes,{stream:count<length}) : String.fromCharCode(...pv.bytes);
    return JSON.stringify(str) + (count<length ? '…' : '');
  }
  if (tag === 8 && !depth) {
    const target = view.record('V32',payload)?.bytes;
    const cls = target && u32(target,24);
    return (cls ? bufferText(view,cls)+' のオブジェクト' : '参照') + ' → ' + valueText(view,payload,depth+1);
  }
  if ((tag === 4 || tag === 6) && depth < 2) {
    const items = view.vector(payload);
    if (items && items.width === (tag===4 ? 4 : 8)) {
      const sample = items.rows.slice(0,3).map(row=>{
        const bytes = Uint8Array.from(row);
        if (tag===4) return valueText(view,u32(bytes),2);
        const key=u32(bytes), utf8=!!(view.record('BF',key)?.bytes[20]&2);
        return JSON.stringify(bufferText(view,key,utf8))+' => '+valueText(view,u32(bytes,4),2);
      });
      if (items.length>sample.length) sample.push('…');
      return tag===4 ? '['+sample.join(', ')+']' : '{'+sample.join(', ')+'}';
    }
  }
  return (kindNames[tag] ?? '値') + ' #' + id;
}

function binding(view, op, unit) {
  const name = opName(op);
  if (!op.operand || !(bindings.has(name) || ((name==='INC'||name==='DEC') && !(op.flags&8)))) return null;
  if (op.flags&128 && !['PADSV','GVSV','DECLARE','SASSIGN','LVALUE'].includes(name)) return null;
  const b = view.record('B32',op.operand)?.bytes;
  return b && u32(b,16)===unit ? {name:bufferText(view,u32(b)),flags:b[12]} : null;
}

export function staticOperand(view, op, unit) {
  if (opName(op)==='CONST') return valueText(view,op.operand);
  return binding(view,op,unit)?.name ?? null;
}

function staticValue(view, op, unit) {
  return staticOperand(view,op,unit) ?? opName(op)+' (#'+op.id+')';
}

function stackRange(view, op, context, length) {
  const name = opName(op);
  let count;
  if (binary.has(name) || name==='STORE' || name==='UNPACK' || refElements.has(name)) count=2;
  else if (elements.has(name)) count=(op.flags&128)?2:1;
  else if (name==='MATCH') count=(op.flags&1)?1:2;
  else if (name==='VEC') count=3;
  else if (unary.has(name) || name==='SASSIGN' || name==='DECLARE' && op.flags&1 || (name==='INC'||name==='DEC') && op.flags&8) count=1;
  else if (counted.has(name)) count=op.operand;
  else if (['PRINT','WARN','DIE','DISCARD'].includes(name) && !(op.flags&16)) count=name==='DISCARD'?1:op.operand;
  else if (marked.has(name) || ['PRINT','WARN','DIE','DISCARD'].includes(name)) {
    const marks=view.vector(u32(context,0xa0),Infinity);
    if (!marks?.rows.length || marks.width!==4) return null;
    const mark=u32(Uint8Array.from(marks.rows.at(-1)));
    count=length-mark+(name==='CALLREF'?1:0);
  } else return null;
  const start=length-count;
  return count>=0 && start>=u32(context,16) ? {start,count} : null;
}

function stackLabel(name, i, count) {
  if (binary.has(name)) return i===0?'左辺':'右辺';
  if (name==='PRINT') return '出力する値 '+(i+1);
  if (name==='DECLARE') return '初期値';
  if (name==='SASSIGN') return '代入する値';
  if (name==='UNPACK') return ['テンプレート','バイト列'][i];
  if (name==='VEC') return ['文字列','位置','ビット幅'][i];
  if (name==='SUBSTR') return ['文字列','開始位置','長さ','置き換える文字列'][i];
  if (name==='INDEX' || name==='RINDEX') return ['対象の文字列','検索する文字列','開始位置'][i];
  if (name==='BLESS') return ['参照','クラス名'][i];
  if (name==='STRING_JOIN') return i===0?'区切り文字':'つなぐ値 '+i;
  if (name==='ENTERSUB') return '引数 '+(i+1);
  if (name==='MATCH') return i===count-1?'正規表現':'対象の文字列';
  if (name==='PRINT_FILE') return i===0?'出力先':'出力する値 '+i;
  if (elements.has(name) || refElements.has(name)) return i===count-1?(name.startsWith('AELEM')?'添字':'キー'):'対象の値';
  if (name==='APUSH' && i===count-1 || name==='APOP') return '対象の配列';
  if (name==='METHOD' && i<2) return ['メソッド名','呼び出し対象'][i];
  if (name==='CALLREF' && i===0) return '呼び出す関数';
  if (name==='REQUIRE') return '読み込む対象';
  return count===1?'対象の値':'値 '+(i+1);
}

export function inspectOp(session, expected, tstates) {
  const {machine,image} = session, unit=expected.unit;
  const view=createDisplayReader(machine.memory,image.kernel.symbols,{maxRows:limit,maxSteps:1400,maxBytes:40000});
  const op=readOp(view,expected.id), owner=view.record('U32',unit)?.bytes;
  const slot=op && owner && rowAt(view,u32(owner,4),op.slot,4);
  if (!slot || u32(slot)!==op.id || op.kind!==expected.kind || op.flags!==expected.flags || op.operand!==expected.operand) return null;
  const name=opName(op), fields=[], expressions=[], inputs=[];
  const named=binding(view,op,unit);
  if (name==='CONST') fields.push(['定数',valueText(view,op.operand)]);
  if (named) fields.push(['変数',named.name]);
  if (name==='ENTER') fields.push(['開始するスコープ','#'+op.operand]);
  if (['COND_EXPR','SELECT','AND','OR','DOR'].includes(name) && op.operand) fields.push(['分岐先のOP','#'+op.operand]);
  if (name==='ENTERSUB' || name==='CODEREF') {
    const fn=view.record('FN32',op.operand)?.bytes;
    if (fn && u32(fn)===unit) fields.push(['関数名',bufferText(view,u32(fn,4))]);
  }
  const seen=new Set();
  function children(id, flatten) {
    while (id && !seen.has(id) && seen.size<limit+2 && expressions.length<limit) {
      seen.add(id);
      const child=readOp(view,id);
      if (!child) break;
      if (flatten && opName(child)==='LIST' && child.child) children(child.child,false);
      else expressions.push(staticValue(view,child,unit));
      id=child.sibling;
    }
    if (id && expressions.at(-1)!=='…') expressions.push('…');
  }
  children(op.child,true);
  let active=false;
  if (session.status==='paused' && session.pauseReason==='op' && machine.cpu.getState().tstates===tstates) {
    const symbols=image.kernel.symbols;
    const x=view.record('X32',u32(view.resident(symbols.M32_EXECUTION,4)))?.bytes;
    const ctx=x && view.attempt(()=>view.read(u16(x),0,0x19c));
    if (ctx && u32(ctx)===unit && u32(ctx,8)===op.id) {
      active=true;
      if (named && name!=='DECLARE') {
        if (named.flags&8) fields.push(['この呼び出しの引数',u32(ctx,0x198)?valueText(view,u32(ctx,0x198)):'[]']);
        else if ((named.flags&1) && op.aux) {
          const gv=view.record('V32',op.aux)?.bytes;
          const slots=gv?.[0]===11 && view.record('V32',u32(gv,12))?.bytes;
          const index=named.flags&4?2:named.flags&2?1:0;
          const row=slots?.[0]===4 && rowAt(view,u32(slots,8),index,4);
          if (row) fields.push(['実行直前の変数の値',valueText(view,u32(row))]);
        } else if (op.aux) {
          const pad=view.record('V32',u32(ctx,0x80))?.bytes;
          const row=pad && rowAt(view,u32(pad,8),op.aux-1,8);
          if (row && u32(row)===op.operand) fields.push(['実行直前の変数の値',valueText(view,u32(row,4))]);
        }
      }
      const av=view.record('V32',u32(ctx,4))?.bytes;
      const v=av && view.record('VC',u32(av,8))?.bytes;
      if (v) {
        if (name==='MARK') fields.push(['記録するスタック位置',u32(v)+'（現在の値の個数）']);
        const range=stackRange(view,op,ctx,u32(v));
        if (range) {
          const {count,start}=range, items=view.vector(u32(av,8),start);
          if (items?.width===4) {
            const first=start-Math.min(start,items.length-items.rows.length);
            for (let i=0;i<Math.min(count,limit);i++) inputs.push([stackLabel(name,i,count),valueText(view,u32(Uint8Array.from(items.rows[first+i])))]);
            if (count>limit) inputs.push(['ほか',(count-limit)+' 個']);
            if (!count) inputs.push(['引数','なし']);
          }
        }
      }
    }
  }
  return {fields,expressions,inputs,active};
}
