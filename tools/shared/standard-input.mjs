// Execution input is separate from the source-loader FIFO on E0/E1.
export class StandardInput {
  constructor(bytes=new Uint8Array(),{closed=true}={}){
    if(!(bytes instanceof Uint8Array)||typeof closed!=='boolean')throw Error('Invalid standard input');
    this.bytes=new Uint8Array(bytes);this.closed=closed;this.position=0;
  }
  ownsPort(address){const p=address&255;return p===0xe2||p===0xe3;}
  input(address){
    const available=this.position<this.bytes.length,p=address&255;
    if(p===0xe3)return Number(available)|Number(this.closed&&!available)*2;
    if(p===0xe2)return available?this.bytes[this.position++]:255;
    return 255;
  }
  reset(){this.position=0;}
  snapshot(){return {version:1,bytes:this.bytes.slice(),position:this.position,closed:this.closed};}
  static restore(saved){
    if(saved?.version!==1||typeof saved.closed!=='boolean'||!(saved.bytes instanceof Uint8Array)||!Number.isSafeInteger(saved.position)||saved.position<0||saved.position>saved.bytes.length)throw Error('Invalid standard input snapshot');
    const input=new StandardInput(saved.bytes,{closed:saved.closed});input.position=saved.position;return input;
  }
}
