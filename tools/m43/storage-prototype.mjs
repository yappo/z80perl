// M43 design experiment. Not attached to the standard CLI/browser machine.
// This device understands addresses and bytes, never paths or Perl objects.
export class StoragePrototype {
  constructor(bytes,{readOnly=false}={}){
    if(!(bytes instanceof Uint8Array)||bytes.length>0xffffffff||typeof readOnly!=='boolean')throw Error('Invalid storage medium');
    this.bytes=bytes.slice();this.readOnly=readOnly;this.reset();
  }
  reset(){this.address=0;this.error=0;}
  ownsPort(address){const p=address&255;return p>=0xa0&&p<=0xab;}
  input(address){
    const p=address&255;
    if(p>=0xa0&&p<=0xa3)return Math.floor(this.address/2**((p-0xa0)*8))&255;
    if(p===0xa4){if(this.address>=this.bytes.length){this.error=1;return 255;}return this.bytes[this.address++];}
    if(p===0xa5)return 1|Number(this.readOnly)*2|Number(this.address<this.bytes.length)*4|Number(this.error!==0)*128;
    if(p===0xa6)return this.error;
    if(p===0xa7)return 1;
    if(p>=0xa8&&p<=0xab)return Math.floor(this.bytes.length/2**((p-0xa8)*8))&255;
    return 255;
  }
  output(address,value){
    const p=address&255;value&=255;
    if(!this.ownsPort(address))return false;
    if(p>=0xa0&&p<=0xa3){
      const weight=2**((p-0xa0)*8),old=Math.floor(this.address/weight)&255;
      this.address+=(value-old)*weight;
    }else if(p===0xa4){
      if(this.address>=this.bytes.length)this.error=1;
      else if(this.readOnly)this.error=2;
      else this.bytes[this.address++]=value;
    }else if(p===0xa6&&value===0)this.error=0;
    return true;
  }
  snapshot(){return {version:1,bytes:this.bytes.slice(),readOnly:this.readOnly,address:this.address,error:this.error};}
  static restore(saved){
    if(saved?.version!==1||!Number.isInteger(saved.address)||saved.address<0||saved.address>0xffffffff||![0,1,2].includes(saved.error))throw Error('Invalid storage snapshot');
    const d=new StoragePrototype(saved.bytes,{readOnly:saved.readOnly});d.address=saved.address;d.error=saved.error;return d;
  }
}
