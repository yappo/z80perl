// Wall clock peripheral. B0=1 captures signed Unix milliseconds; B1 reads
// eight little-endian bytes. No Perl values, arithmetic or sleep in the device.
export class ClockDevice {
  constructor({now = Date.now} = {}) {
    if (typeof now !== 'function') throw Error('Invalid clock source');
    this.now = now; this.reset();
  }
  ownsPort(address) { const p=address&255; return p===0xb0 || p===0xb1; }
  reset() { this.bytes = Array(8).fill(0); this.cursor = 8; }
  output(address,value) {
    if (!this.ownsPort(address)) return false;
    if ((address&255)===0xb0 && value===1) {
      const ms=this.now();
      if (!Number.isSafeInteger(ms)) throw Error('Invalid wall-clock milliseconds');
      let n=BigInt.asUintN(64,BigInt(ms));
      this.bytes=Array.from({length:8},()=>{const b=Number(n&255n);n>>=8n;return b;});
      this.cursor=0;
    }
    return true;
  }
  input(address) {
    if ((address&255)===0xb0) return 1;
    if ((address&255)!==0xb1 || this.cursor===8) return 255;
    return this.bytes[this.cursor++];
  }
  snapshot() { return {version:1,bytes:[...this.bytes],cursor:this.cursor}; }
  static restore(saved,options) {
    if(saved?.version!==1 || !Array.isArray(saved.bytes) || saved.bytes.length!==8 ||
       !saved.bytes.every(n=>Number.isInteger(n)&&n>=0&&n<=255) ||
       !Number.isInteger(saved.cursor)||saved.cursor<0||saved.cursor>8) throw Error('Invalid clock snapshot');
    const d=new ClockDevice(options);d.bytes=[...saved.bytes];d.cursor=saved.cursor;return d;
  }
}
