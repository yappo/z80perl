import test from 'node:test';
import assert from 'node:assert/strict';
import {word} from '../bank-b4/fixture.mjs';
import {fixture,run} from './fixture.mjs';
import {record,pv,u32,storedId} from '../bank-b4/inspect.mjs';
import {set,load} from '../bank-runtime/fixture.mjs';
const body=`CALL source32_prepare\nJR C,lexer_done\nLD IX,0x1234\nLD IY,0xABCD\nlexer_loop:\nCALL lexer32_next\nJR C,lexer_done\ntoken_ready:\nNOP\nLD HL,(CC32_TOKEN)\nLD A,H\nOR L\nJR NZ,lexer_loop\nlexer_done:\nLD A,(CC32_ERRNO)\nLD (0xE820),A\nLD (0xE824),IX\nLD (0xE826),IY\nlive:\nNOP`;
function tokens(source,{prepare='',afterToken='',...options}={}){
 const f=fixture(source,prepare+'\n'+body.replace('token_ready:\nNOP\n','token_ready:\nNOP\n'+afterToken+'\n'),{maxTstates:20_000_000,...options}),out=[];
 while(true){
  f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&[f.symbols.TOKEN_READY,f.symbols.LIVE].includes(m.cpu.getState().registers.pc));
  assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));
  if(f.machine.cpu.getState().registers.pc===f.symbols.LIVE)break;
  const kind=f.memory.read(f.symbols.CC32_TOKEN),name=kind===0?'EOF':Object.entries(f.symbols).find(([k,v])=>k.startsWith('TOK_')&&v===kind)?.[0].slice(4),id=storedId(f,f.symbols.CC32_TOKEN_VALUE),loc=record(f,'T32_NAMESPACE',storedId(f,f.symbols.CC32_TOKEN_LOCATION),16);
  let value=null,readonly=false;
  if(name==='DIAGNOSTIC'||name==='DIAGNOSTICP'){value=id;}
  else if(name==='INT'){value=(id<<16)>>16;}
  else if(id){const v=record(f,'V32_NAMESPACE',id);readonly=!!(v[1]&128);value=v[0]===2?Buffer.from(pv(f,id)).toString('latin1'):v[0]>=15?Number(v[0]===17?Buffer.from(v).readDoubleLE(8):v[0]===16?Buffer.from(v).readBigUInt64LE(8):Buffer.from(v).readBigInt64LE(8)):(u32(v,8)<<16)>>16;}
  out.push({name,value,readonly,id,line:u32(loc,4),position:u32(loc,8),column:u32(loc,12)});
  assert.ok(out.length<1000);f.machine.advance(1);
 }
 const error=f.memory.read(0xE820);if(error!==31){assert.equal(word(f.memory,0xE824),0x1234);assert.equal(word(f.memory,0xE826),0xabcd);}run(f);return {out,error,f};
}
const brief=o=>o.map(({name,value})=>value===null?name:[name,value]);
const cases=[
 ['"${a[0]}"', ['QSTART',['ELEMVAR','a'],'LBRACKET',['INT',0],'RBRACKET','QEND','EOF']],
 ['length==3', ['LENGTH','EQ',['INT',3],'EOF']],
 ['(BEGIN=>1,END=>2)', ['LPAREN',['STRING','BEGIN'],'COMMA',['INT',1],'COMMA',['STRING','END'],'COMMA',['INT',2],'RPAREN','EOF']],
 ['my $x=42; print $x;', ['MY',['VAR','x'],'EQUAL',['INT',42],'SEMI','PRINT',['VAR','x'],'SEMI','EOF']],
 ['0 32767 32768 65535 65536 999999', [['INT',0],['INT',32767],['NUMBER',32768],['NUMBER',65535],['NUMBER',65536],['NUMBER',999999],'EOF']],
 ["'hello' '' 'a\\nb'",[['STRING','hello'],['STRING',''],['STRING','a\\nb'],'EOF']],
 ['"hello $x!"',['QSTART',['STRING','hello '],['VAR','x'],['STRING','!'],'QEND','EOF']],
 ['"${a}x$a:ok"',['QSTART',['VAR','a'],['STRING','x'],['VAR','a'],['STRING',':ok'],'QEND','EOF']],
 ['q{a{b}c} qq{x\n$a}',[['STRING','a{b}c'],'QSTART',['STRING','x\n'],['VAR','a'],'QEND','EOF']],
 ['qw(a b c)', ['LPAREN',['STRING','a'],'COMMA',['STRING','b'],'COMMA',['STRING','c'],'RPAREN','EOF']],
 ['qw{a{b} c}', ['LPAREN',['STRING','a{b}'],'COMMA',['STRING','c'],'RPAREN','EOF']],
 ['@x $x[0] %x $x{foo} $#x', [['AVAR','x'],['ELEMVAR','x'],'LBRACKET',['INT',0],'RBRACKET',['HVAR','x'],['HELEMVAR','x'],'HOPEN',['STRING','foo'],'RBRACE',['LASTVAR','x'],'EOF']],
 ['$$x @$x %$x ${$x}', ['DOLLAR',['VAR','x'],'ATD',['VAR','x'],'HASHD',['VAR','x'],'DOLLAR','HOPEN',['VAR','x'],'RBRACE','EOF']],
 ['(undef=>1,print=>2)', ['LPAREN',['STRING','undef'],'COMMA',['INT',1],'COMMA',['STRING','print'],'COMMA',['INT',2],'RPAREN','EOF']],
 ['sub f { return 1 } f() \\&f', ['SUB',['IDENT','f'],'LBRACE','RETURN',['INT',1],'RBRACE',['IDENT','f'],'LPAREN','RPAREN','CODEREF',['IDENT','f'],'EOF']],
 ['sub { print 1 }', ['SUB','LBRACE','PRINT',['INT',1],'RBRACE','EOF']],
 ['my $x=+{a=>1}; $x->{a}', ['MY',['VAR','x'],'EQUAL','PLUS','ANONHASH',['STRING','a'],'COMMA',['INT',1],'RBRACE','SEMI',['VAR','x'],'ARROW','HOPEN',['STRING','a'],'RBRACE','EOF']],
 // This fixture does not feed tokens back into the parser. Context-dependent
 // *, / and // are covered by complete programs in m36-language.test.mjs.
 ['+ ++ += - -- -= -> . .=', ['PLUS','INC','AADD','MINUS','DEC','ASUB','ARROW','DOT','ACAT','EOF']],
 ['$1', [['VAR','1'],'EOF']],
 ['m/x/', ['MSTART',['STRING','x'],'REND','EOF']],
 ['qr{x}', ['QRSTART',['STRING','x'],'REND','EOF']],
 ['**', ['GLOBSTAR','GLOBSTAR','EOF']],
 ['= == != ! > >= && || ? :', ['EQUAL','EQ','NE','NOT','GT','GE','AND','OR','QUESTION','COLON','EOF']],
 ['$!', [['VAR','!'],'EOF']],
 ['::', [['STRING','::'],'EOF']],
 ['q(x)', [['STRING','x'],'EOF']],
 ['qq(x)', ['QSTART',['STRING','x'],'QEND','EOF']],
 ['"$a[0]"', ['QSTART',['ELEMVAR','a'],'LBRACKET',['INT',0],'RBRACKET','QEND','EOF']],
 ['"$a->x"', ['QSTART',['VAR','a'],['STRING','->x'],'QEND','EOF']],
 ['print #comment\n (1); #end', ['PRINTP','LPAREN',['INT',1],'RPAREN','SEMI','EOF']],
 ['qw() "" q{}', ['LPAREN','RPAREN','QSTART','QEND',['STRING',''],'EOF']],
];
for(const [source,expected] of cases)test(`Z80 lexer preserves token values for ${JSON.stringify(source)}`,()=>{const {out,error}=tokens(source);assert.equal(error,0);assert.deepEqual(brief(out),expected);assert.ok(out.filter(x=>x.value!==null&&x.name!=='INT').every(x=>x.readonly));});
for(const k of ['bless','caller','length','index','substr','join','ref','exists','delete','scalar','push','unshift','defined','undef','print'])test(`Z80 lexer distinguishes ${k} parenthesized call after trivia`,()=>{const {out,error}=tokens(`${k} #x\n (1)`);assert.equal(error,0);assert.equal(out[0].name,k.toUpperCase()+'P');});
for(const source of ['@1','%1','@#x'])test(`lexer rejects unsupported spelling ${JSON.stringify(source)}`,()=>{assert.equal(tokens(source).error,32);});
for(const source of ['0xGG','0b2','09',"'unfinished",'"unfinished','q{unfinished','qw(a','"$','"${'])test(`lexer rejects unterminated or invalid quote ${JSON.stringify(source)}`,()=>{assert.equal(tokens(source).error,31);});
for(const [source,kind,op] of [['warn(1)','DIAGNOSTICP',25],['die(1)','DIAGNOSTICP',26],['warn 1','DIAGNOSTIC',25],['die 1','DIAGNOSTIC',26]])test('diagnostic keyword '+source,()=>{const r=tokens(source);assert.equal(r.error,0);assert.equal(r.out[0].name,kind);assert.equal(r.out[0].value,op);});
for(const source of ['map {} @a','sort {} @a'])test(`lexer retains syntax rejection for ${source}`,()=>{assert.equal(tokens(source).error,29);});
test('location records retain line, byte position and column through comments',()=>{const {out,error}=tokens('#x\nmy\t$a = 1;');assert.equal(error,0);assert.deepEqual(out.slice(0,4).map(t=>[t.line,t.position,t.column]),[[2,3,1],[2,6,4],[2,9,7],[2,11,9]]);});
test('lexer names do not refer back to the unit source buffer',()=>{const {out,error}=tokens('$persistent',{forget:true});assert.equal(error,0);assert.deepEqual(brief(out),[['VAR','persistent'],'EOF']);});
const patchByte=(position,byte)=>`${load('0xE810')}\nLD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE\n${set('BF_DST_POS',position)}\n${set('BF_COUNT',1)}\nLD A,${byte}\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed`;
for(const length of [4095,4096,4097])test(`quoted literal snapshot spans ${length} payload bytes`,()=>{
 const {out,error}=tokens({length:length+2,byte:97},{beforeContext:patchByte(0,39)+'\n'+patchByte(length+1,39),maxTstates:180_000_000});assert.equal(error,0);assert.equal(out[0].value,'a'.repeat(length));assert.equal(out[1].name,'EOF');
});
test('a name spanning source and scratch pages retains all bytes',()=>{const {out,error}=tokens({length:4098,byte:97},{beforeContext:patchByte(0,36),maxTstates:180_000_000});assert.equal(error,0);assert.equal(out[0].name,'VAR');assert.equal(out[0].value,'a'.repeat(4097));});
test('token location beyond 64 KiB remains a u32 byte position and column',()=>{const {out,error,f}=tokens({length:65539,byte:32,tailByte:49},{maxTstates:400_000_000});assert.equal(error,0);assert.equal(out[0].position,65538);assert.equal(out[0].column,65539);assert.equal(out[0].value,1);console.log(JSON.stringify({sourceBytes:65539,tstates:f.machine.cpu.getState().tstates}));});
for(const [source,ns,budget] of [['$'+'a'.repeat(257),'VC_NAMESPACE',0],['$a','BF_NAMESPACE',0],['1','T32_NAMESPACE',0],['"abc" "def"','V32_NAMESPACE',1]])test(`lexer rolls back ${source} after ${budget} available ${ns} identities`,()=>{const {error}=tokens(source,{prepare:set(ns+'+4',budget?0x100000000-budget:0)});assert.equal(error,7);});

for(const source of ['"abc"'])test(`one available SV identity suffices for literal ${source}`,()=>{const {error}=tokens(source,{prepare:set('V32_NAMESPACE+4',0xffffffff)});assert.equal(error,0);});

test('short lexer text needs no scratch vector identity',()=>{const {error}=tokens('$a',{prepare:set('VC_NAMESPACE+4',0)});assert.equal(error,0);});

for(const source of ['1','1 2 32767'])test(`integer tokens need no SV identity: ${source}`,()=>{
 const {error,f}=tokens(source,{prepare:set('V32_NAMESPACE+4',0)});assert.equal(error,0);
});

for(const length of [256,257])test(`comment scanning preserves a ${length}-byte pending name`,()=>{
 const name='n'.repeat(length);
 const {out,error}=tokens(`$${name} #comment\n;`,{maxTstates:100_000_000});
 assert.equal(error,0);assert.deepEqual(brief(out),[['VAR',name],'SEMI','EOF']);
});

// Names are compiler data. Reusing them must not coalesce Perl constants or
// make a partial byte comparison conflate identifiers.
test('repeated variable names reuse one unit-owned PV across sigils and interpolation',()=>{
 const {out,error}=tokens('$alpha @alpha %alpha "$alpha"');assert.equal(error,0);
 const names=out.filter(t=>['VAR','AVAR','HVAR'].includes(t.name));
 assert.equal(names.length,4);assert.equal(new Set(names.map(t=>t.id)).size,1);
 assert.ok(names.every(t=>t.readonly&&t.value==='alpha'));
});
test('ordinary literals retain distinct SVs from cached variable names',()=>{
 const {out,error}=tokens(`$alpha "alpha" 'alpha' $alpha`);assert.equal(error,0);
 const names=out.filter(t=>t.name==='VAR'),strings=out.filter(t=>t.name==='STRING');
 assert.equal(names[0].id,names[1].id);assert.equal(strings.length,2);
 assert.equal(new Set([names[0].id,...strings.map(t=>t.id)]).size,3);
});
for(const length of [27,28])test(`name-cache boundary preserves ${length}-byte distinct names and full identities`,()=>{
 const a='a'.repeat(length-1)+'b',b='a'.repeat(length-1)+'f';
 const {out,error}=tokens(`$${a} $${b} $${a} $${b}`,{prepare:set('V32_NAMESPACE+4',0x01010001)});
 assert.equal(error,0);assert.deepEqual(out.filter(t=>t.name==='VAR').map(t=>t.value),[a,b,a,b]);
 assert.ok(out.filter(t=>t.name==='VAR').every(t=>t.id>=0x01010001));
});
test('a name-cache hit needs no second buffer or scalar identity',()=>{
 const {error}=tokens('$a $a',{afterToken:set('V32_NAMESPACE+4',0)+'\n'+set('BF_NAMESPACE+4',0)});assert.equal(error,0);
});

for(const [source,expected] of [
 ['$A::x @::a %main::h $A::B::a[0]', [['VAR','A::x'],['AVAR','::a'],['HVAR','main::h'],['ELEMVAR','A::B::a'],'LBRACKET',['INT',0],'RBRACKET','EOF']],
 ['package A::B;our $x;', ['PACKAGE',['IDENT','A::B'],'SEMI','OUR',['VAR','x'],'SEMI','EOF']],
 ['"$a::b"', ['QSTART',['VAR','a::b'],'QEND','EOF']],
])test('M23 lexer reads qualified names: '+source,()=>{const r=tokens(source);assert.equal(r.error,0);assert.deepEqual(brief(r.out),expected);});

for(const source of ['..','...','&&=','||=','//=','x','x=','2x3','(2)x3'])test(`M31 lexer accepts ${source}`,()=>{assert.equal(tokens(source).error,0);});

for(const input of ['1.0','1e2','32768'])test('M39 wide token owns a numeric scalar: '+input,()=>{const {out,error}=tokens(input);assert.equal(error,0);assert.equal(out[0].name,'NUMBER');assert.equal(out[0].value,Number(input));assert(out[0].readonly);assert.equal(tokens(input,{prepare:set('V32_NAMESPACE+4',0)}).error,7);});

test("M37 interpolation accepts an array token",()=>{assert.equal(tokens('"@a"').error,0);});

// < needs parser context after readline syntax was added; a token-only driver
// never feeds its INT tokens back into the parser and cannot establish it.
test('lexer and parser distinguish numeric comparisons from angle input',async()=>{
 const {ExecutionSession,imageText,metadata,source,run}=await import('../bank-b6/fixture.mjs');
 const {reference}=await import('../../tools/m41/reference.mjs');
 const code='my$a=1;my$b=2;print $a<$b,":",$a<=$b,":",$a<=>$b;if(0){my$x=<FH>;}';
 const p=reference('m59-lexer-comparisons',code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
});
