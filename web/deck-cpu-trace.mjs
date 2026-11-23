// One fixed-width row per completed guest instruction, in execution order.
import {sampleCpuBus} from './deck-bus.mjs';

export const regNames = ['PC','SP','AF','BC','DE','HL','IX','IY','AF′','BC′','DE′','HL′'];
export const pinNames = ['M1','MREQ','IORQ','RD','WR','RFSH','HALT','BUSAK'];
const stride = regNames.length + 3; // registers, starting PC, bus address, pins/data
const pinKeys = pinNames.map(name => name.toLowerCase());
const pinMask = p => +p.m1 | p.mreq << 1 | p.iorq << 2 | p.rd << 3 | p.wr << 4 |
  p.rfsh << 5 | p.halt << 6 | p.busak << 7;

export function instructionTrace(machine, capacity = 16384) {
  const rows = new Uint16Array(stride * capacity);
  let nextPc = machine.cpu.getState().registers.pc;
  let count = 0, changes = 0;
  let busPins, busData, completedBus, completedState;

  function record(state) {
    const i = (count % capacity) * stride;
    const r = state.registers, s = state.shadowRegisters;
    rows[i] = r.pc;
    rows[i+1] = r.sp;
    rows[i+2] = r.a << 8 | r.f;
    rows[i+3] = r.b << 8 | r.c;
    rows[i+4] = r.d << 8 | r.e;
    rows[i+5] = r.h << 8 | r.l;
    rows[i+6] = r.ix;
    rows[i+7] = r.iy;
    rows[i+8] = s.a << 8 | s.f;
    rows[i+9] = s.b << 8 | s.c;
    rows[i+10] = s.d << 8 | s.e;
    rows[i+11] = s.h << 8 | s.l;
    rows[i+12] = nextPc;
    nextPc = r.pc;
    completedState = state;
    completedBus = busPins ? {pins:busPins,data:busData} : sampleCpuBus(machine);
    const {pins,data} = completedBus;
    rows[i+13] = pins.addr;
    rows[i+14] = pinMask(pins) << 8 | data;
    busPins = null;
    if (count) {
      const prev = ((count-1) % capacity) * stride;
      for (let k = 0; k < regNames.length; k++) if (rows[i+k] !== rows[prev+k]) changes |= 1 << k;
    }
    count++;
  }

  return {
    complete:record,
    // At the boundary the pins may already be idle. Keep the last actual
    // transfer, using the value already supplied by the device for this tick.
    bus(pins,input) {
      if ((pins.mreq || pins.iorq) && (pins.rd || pins.wr)) {
        busPins = pins;
        busData = pins.wr ? pins.dataOut : input;
      }
    },
    get count() { return count; },
    frame() {
      const {registers,shadowRegisters,tstates} = completedState ?? machine.cpu.getState();
      const frame = {count, changes, registers,shadowRegisters,tstates,bus:completedBus ?? sampleCpuBus(machine)};
      changes = 0;
      return frame;
    },
    history() {
      const length = Math.min(capacity, count);
      const start = count - length;
      const first = (start % capacity) * stride;
      const head = rows.subarray(first, Math.min(first + length * stride, rows.length));
      const result = new Uint16Array(length * stride);
      result.set(head);
      result.set(rows.subarray(0, result.length - head.length), head.length);
      return {first:start + 1, length, rows:result};
    }
  };
}

export function historyState(history, index) {
  const i = index * stride;
  const words = history.rows;
  const bus = words[i+14], pins = {addr:words[i+13]};
  for (let k = 0; k < pinKeys.length; k++) pins[pinKeys[k]] = !!(bus & (256 << k));
  const registers = {}, shadowRegisters = {};
  regNames.forEach((name,k) => {
    (k < 8 ? registers : shadowRegisters)[name.slice(0,2).toLowerCase()] = words[i+k];
  });
  registers.f = registers.af & 255;
  return {registers, shadowRegisters, bus:{pins,data:bus & 255}, startPc:words[i+12], count:history.first+index};
}
