// Numeric addresses are implementation-dependent. Only these original
// reference-display fixtures may compare object identity independently of
// that number; arbitrary strings and all other fixtures remain byte-exact.
const identitySources=new Set([
 'my $f=sub{7};my $s="$f";print $f,"|",$s,"|","".$f;warn $f,"\n";',
 'my $x=3;my $r=\\$x;print $r," / $r",ref $r;',
]);
export function observableIdentity(source,result){
 if(!identitySources.has(source))return result;
 const identities=new Map();
 const normalize=text=>text.replace(/(CODE|SCALAR|ARRAY|HASH)\(0x([0-9a-f]+)\)/gi,(_,type,hex)=>{
  const key=type+':'+BigInt('0x'+hex).toString(16);
  if(!identities.has(key))identities.set(key,identities.size+1);
  return type+'(identity '+identities.get(key)+')';
 });
 return {...result,stdout:normalize(result.stdout),stderr:normalize(result.stderr)};
}
export function compareObservable(source,actual,expected){
 const exact=JSON.stringify(actual)===JSON.stringify(expected);
 const equal=exact||JSON.stringify(observableIdentity(source,actual))===JSON.stringify(observableIdentity(source,expected));
 return {equal,exact,reason:equal&&!exact?'reference identity retained; numeric representation changed':null};
}

// D119 corrects an old implementation error. Keep the old observation intact
// and accept this change only when the fixed reference independently agrees.
export function compareMigration(source,actual,expected,reference){
 const previous=compareObservable(source,actual,expected);
 if(previous.equal)return {...previous,correction:null};
 const corrected={stdout:'',stderr:'',code:0,termination:'normal',fault:null};
 const old={stdout:'',stderr:'Z80 syntax error at case.pl line 1.\n',code:29,termination:'abnormal',fault:null};
 if(source==='sub F (){F(1)}'&&JSON.stringify(expected)===JSON.stringify(old)&&
    JSON.stringify(actual)===JSON.stringify(corrected)&&reference?.status===0&&
    !reference.error&&!reference.signal&&reference.stdout===''&&reference.stderr==='')
  return {equal:true,exact:false,correction:'D119',reason:'A prototype becomes visible after its definition completes; fixed Perl agrees'};
 return {...previous,correction:null};
}
