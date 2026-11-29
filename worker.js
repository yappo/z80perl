// z80emuweb/packages/core-z80/src/flags.ts
var FLAG_S = 128;
var FLAG_Z = 64;
var FLAG_Y = 32;
var FLAG_H = 16;
var FLAG_X = 8;
var FLAG_PV = 4;
var FLAG_N = 2;
var FLAG_C = 1;
function parity8(value) {
  let bits = value & 255;
  let count = 0;
  for (let i = 0; i < 8; i += 1) {
    count += bits & 1;
    bits >>= 1;
  }
  return count % 2 === 0;
}

// z80emuweb/packages/core-z80/src/types.ts
var Z80_IDLE_PINS_OUT = Object.freeze({
  addr: 0,
  dataOut: null,
  m1: false,
  mreq: false,
  iorq: false,
  rd: false,
  wr: false,
  rfsh: false,
  halt: false,
  busak: false
});
var Z80_DEFAULT_PINS_IN = Object.freeze({
  data: 255,
  wait: false,
  int: false,
  nmi: false,
  busrq: false,
  reset: false
});

// z80emuweb/packages/core-z80/src/timing-definitions.ts
var READ_CYCLE_TEMPLATE = Object.freeze({
  tStates: 3,
  waitSamplePhases: Object.freeze([2]),
  idleTailTStates: 0
});
var WRITE_CYCLE_TEMPLATE = Object.freeze({
  tStates: 3,
  waitSamplePhases: Object.freeze([2]),
  idleTailTStates: 0
});
var IO_READ_CYCLE_TEMPLATE = Object.freeze({
  tStates: 4,
  waitSamplePhases: Object.freeze([3]),
  idleTailTStates: 0
});
var IO_WRITE_CYCLE_TEMPLATE = Object.freeze({
  tStates: 4,
  waitSamplePhases: Object.freeze([3]),
  idleTailTStates: 0
});
var FETCH_CYCLE_TEMPLATE = Object.freeze({
  tStates: 4,
  waitSamplePhases: Object.freeze([2]),
  idleTailTStates: 0
});
var INT_ACK_CYCLE_TEMPLATE = Object.freeze({
  tStates: 6,
  waitSamplePhases: Object.freeze([4]),
  idleTailTStates: 0
});
var HALT_FETCH_CYCLE_TEMPLATE = Object.freeze({
  tStates: 4,
  waitSamplePhases: Object.freeze([2]),
  idleTailTStates: 0
});
var DEFAULT_CYCLE_SET = Object.freeze({
  fetchOpcode: FETCH_CYCLE_TEMPLATE,
  intAck: INT_ACK_CYCLE_TEMPLATE,
  memRead: READ_CYCLE_TEMPLATE,
  memWrite: WRITE_CYCLE_TEMPLATE,
  ioRead: IO_READ_CYCLE_TEMPLATE,
  ioWrite: IO_WRITE_CYCLE_TEMPLATE,
  haltFetch: HALT_FETCH_CYCLE_TEMPLATE
});
function makeMnemonicTag(space, opcode) {
  return `${space.toUpperCase()}_${opcode.toString(16).padStart(2, "0").toUpperCase()}`;
}
function buildSpaceDefinitions(space) {
  return Object.freeze(
    Array.from(
      { length: 256 },
      (_unused, opcode) => Object.freeze({
        space,
        opcode,
        mnemonicTag: makeMnemonicTag(space, opcode),
        cycles: DEFAULT_CYCLE_SET
      })
    )
  );
}
var Z80_TIMING_DEFINITION_TABLE = Object.freeze({
  base: buildSpaceDefinitions("base"),
  cb: buildSpaceDefinitions("cb"),
  ed: buildSpaceDefinitions("ed"),
  dd: buildSpaceDefinitions("dd"),
  fd: buildSpaceDefinitions("fd"),
  ddcb: buildSpaceDefinitions("ddcb"),
  fdcb: buildSpaceDefinitions("fdcb")
});
function getTimingDefinition(space, opcode) {
  const clamped = opcode & 255;
  const definition = Z80_TIMING_DEFINITION_TABLE[space][clamped];
  if (!definition) {
    throw new Error(`Missing timing definition: ${space} opcode=0x${clamped.toString(16).padStart(2, "0")}`);
  }
  return definition;
}

// z80emuweb/packages/core-z80/src/z80-cpu.ts
var RST_VECTOR_BY_OPCODE = /* @__PURE__ */ new Map([
  [199, 0],
  [207, 8],
  [215, 16],
  [223, 24],
  [231, 32],
  [239, 40],
  [247, 48],
  [255, 56]
]);
function clamp8(value) {
  return value & 255;
}
function clamp16(value) {
  return value & 65535;
}
function signExtend8(value) {
  return (value & 128) !== 0 ? value - 256 : value;
}
function halfCarryAdd8(left, right, carry) {
  return ((left & 15) + (right & 15) + carry & 16) !== 0;
}
function halfCarrySub8(left, right, carry) {
  return ((left & 15) - (right & 15) - carry & 16) !== 0;
}
function overflowAdd8(left, right, result) {
  return ((left ^ result) & (right ^ result) & 128) !== 0;
}
function overflowSub8(left, right, result) {
  return ((left ^ right) & (left ^ result) & 128) !== 0;
}
function normalizePinsIn(input) {
  return {
    data: clamp8(input.data),
    wait: Boolean(input.wait),
    int: Boolean(input.int),
    nmi: Boolean(input.nmi),
    busrq: Boolean(input.busrq),
    reset: Boolean(input.reset)
  };
}
var Z80Cpu = class {
  options;
  // 1 T-state ごとに消費するマイクロオペレーション列。
  queue = [];
  pinsOut = { ...Z80_IDLE_PINS_OUT };
  regs = {
    a: 0,
    f: 0,
    b: 0,
    c: 0,
    d: 0,
    e: 0,
    h: 0,
    l: 0,
    ix: 0,
    iy: 0,
    sp: 65535,
    pc: 0,
    i: 0,
    r: 0
  };
  shadowRegs = {
    a: 0,
    f: 0,
    b: 0,
    c: 0,
    d: 0,
    e: 0,
    h: 0,
    l: 0
  };
  iff1 = false;
  iff2 = false;
  im = 0;
  halted = false;
  pendingInt = false;
  pendingIntDataBus;
  pendingNmi = false;
  prevNmi = false;
  deferInterruptAcceptance = false;
  tstates = 0;
  atCycleBoundary = true;
  executingStep;
  activeTiming = getTimingDefinition("base", 0);
  constructor(options) {
    this.options = options ?? {};
  }
  reset() {
    this.queue.length = 0;
    this.atCycleBoundary = true;
    this.executingStep = void 0;
    this.pinsOut = { ...Z80_IDLE_PINS_OUT };
    this.regs.a = 0;
    this.regs.f = 0;
    this.regs.b = 0;
    this.regs.c = 0;
    this.regs.d = 0;
    this.regs.e = 0;
    this.regs.h = 0;
    this.regs.l = 0;
    this.regs.ix = 0;
    this.regs.iy = 0;
    this.regs.sp = 65535;
    this.regs.pc = 0;
    this.regs.i = 0;
    this.regs.r = 0;
    this.shadowRegs.a = 0;
    this.shadowRegs.f = 0;
    this.shadowRegs.b = 0;
    this.shadowRegs.c = 0;
    this.shadowRegs.d = 0;
    this.shadowRegs.e = 0;
    this.shadowRegs.h = 0;
    this.shadowRegs.l = 0;
    this.iff1 = false;
    this.iff2 = false;
    this.im = 0;
    this.halted = false;
    this.pendingInt = false;
    this.pendingIntDataBus = void 0;
    this.pendingNmi = false;
    this.prevNmi = false;
    this.deferInterruptAcceptance = false;
    this.tstates = 0;
    this.activeTiming = getTimingDefinition("base", 0);
  }
  tick(input) {
    const sampledInput = normalizePinsIn(input);
    if (sampledInput.reset) {
      this.reset();
      return this.getPinsOut();
    }
    if (sampledInput.nmi && !this.prevNmi) {
      this.pendingNmi = true;
    }
    this.prevNmi = sampledInput.nmi;
    this.pendingInt = sampledInput.int;
    this.pendingIntDataBus = sampledInput.int ? sampledInput.data : void 0;
    if (sampledInput.busrq && this.atCycleBoundary) {
      this.pinsOut = this.composePinsOut(() => this.pins({ busak: true }));
      this.tstates += 1;
      return this.getPinsOut();
    }
    if (this.queue.length === 0) {
      this.scheduleNextInstruction();
    }
    const step = this.queue[0];
    if (!step) {
      this.pinsOut = this.composePinsOut(() => ({ ...Z80_IDLE_PINS_OUT }));
      this.tstates += 1;
      return this.getPinsOut();
    }
    this.atCycleBoundary = false;
    const waitActive = Boolean(step.waitable) && sampledInput.wait;
    this.pinsOut = this.composePinsOut(step.pins);
    if (!waitActive) {
      this.executingStep = step;
      step.action?.(sampledInput);
      this.executingStep = void 0;
      this.atCycleBoundary = Boolean(step.cycleEnd);
      this.queue.shift();
    }
    this.tstates += 1;
    return this.getPinsOut();
  }
  getPinsOut() {
    return { ...this.pinsOut };
  }
  getState() {
    return {
      registers: { ...this.regs },
      shadowRegisters: { ...this.shadowRegs },
      iff1: this.iff1,
      iff2: this.iff2,
      im: this.im,
      halted: this.halted,
      pendingNmi: this.pendingNmi,
      pendingInt: this.pendingInt,
      pendingIntDataBus: this.pendingIntDataBus,
      tstates: this.tstates,
      queueDepth: this.queue.length
    };
  }
  loadState(state) {
    this.queue.length = 0;
    this.atCycleBoundary = true;
    this.executingStep = void 0;
    this.regs.a = state.registers.a & 255;
    this.regs.f = state.registers.f & 255;
    this.regs.b = state.registers.b & 255;
    this.regs.c = state.registers.c & 255;
    this.regs.d = state.registers.d & 255;
    this.regs.e = state.registers.e & 255;
    this.regs.h = state.registers.h & 255;
    this.regs.l = state.registers.l & 255;
    this.regs.ix = state.registers.ix & 65535;
    this.regs.iy = state.registers.iy & 65535;
    this.regs.sp = state.registers.sp & 65535;
    this.regs.pc = state.registers.pc & 65535;
    this.regs.i = state.registers.i & 255;
    this.regs.r = state.registers.r & 255;
    this.shadowRegs.a = (state.shadowRegisters?.a ?? 0) & 255;
    this.shadowRegs.f = (state.shadowRegisters?.f ?? 0) & 255;
    this.shadowRegs.b = (state.shadowRegisters?.b ?? 0) & 255;
    this.shadowRegs.c = (state.shadowRegisters?.c ?? 0) & 255;
    this.shadowRegs.d = (state.shadowRegisters?.d ?? 0) & 255;
    this.shadowRegs.e = (state.shadowRegisters?.e ?? 0) & 255;
    this.shadowRegs.h = (state.shadowRegisters?.h ?? 0) & 255;
    this.shadowRegs.l = (state.shadowRegisters?.l ?? 0) & 255;
    this.iff1 = state.iff1;
    this.iff2 = state.iff2;
    this.im = state.im;
    this.halted = state.halted;
    this.pendingNmi = state.pendingNmi;
    this.pendingInt = state.pendingInt ?? state.pendingIntDataBus !== void 0;
    this.pendingIntDataBus = state.pendingIntDataBus;
    this.prevNmi = false;
    this.deferInterruptAcceptance = false;
    this.tstates = state.tstates;
    this.pinsOut = { ...Z80_IDLE_PINS_OUT, halt: this.halted };
    this.activeTiming = getTimingDefinition("base", 0);
  }
  composePinsOut(producer) {
    const raw = typeof producer === "function" ? producer() : producer;
    const addr = clamp16(raw.addr);
    const dataOut = raw.dataOut === null ? null : clamp8(raw.dataOut ?? 0);
    return {
      addr,
      dataOut,
      m1: Boolean(raw.m1),
      mreq: Boolean(raw.mreq),
      iorq: Boolean(raw.iorq),
      rd: Boolean(raw.rd),
      wr: Boolean(raw.wr),
      rfsh: Boolean(raw.rfsh),
      halt: this.halted,
      busak: Boolean(raw.busak)
    };
  }
  pins(partial) {
    return {
      ...Z80_IDLE_PINS_OUT,
      ...partial,
      addr: clamp16(partial.addr ?? 0),
      dataOut: partial.dataOut === null || partial.dataOut === void 0 ? null : clamp8(partial.dataOut),
      halt: Boolean(partial.halt ?? false),
      busak: Boolean(partial.busak ?? false)
    };
  }
  enqueueStep(pins, action, waitable = false) {
    this.queue.push({ pins, action, waitable });
  }
  // Register updates do not create T-states. Attach them to the last scheduled
  // phase; decoder callbacks may also append an effect to the phase executing now.
  enqueueEffect(action) {
    const tail = this.queue[this.queue.length - 1];
    if (!tail || tail === this.executingStep) {
      action();
      return;
    }
    const previous = tail.action;
    tail.action = (input) => {
      previous?.(input);
      action();
    };
  }
  endCycle() {
    const tail = this.queue[this.queue.length - 1];
    if (tail) tail.cycleEnd = true;
  }
  // Extend a bus cycle unless the instruction specifies a separate internal cycle.
  enqueueIdle(count, extendPrevious = true) {
    if (count === 0) return;
    const tail = this.queue[this.queue.length - 1];
    if (extendPrevious && tail) tail.cycleEnd = false;
    for (let i = 0; i < count; i += 1) {
      this.enqueueStep(() => this.pins({}));
    }
    this.endCycle();
  }
  enqueueReadPc(target) {
    this.enqueueReadMem(() => this.regs.pc, (value) => {
      this.regs.pc = clamp16(this.regs.pc + 1);
      target(value);
    });
  }
  enqueueReadMem(addr, target) {
    const cycle = this.getCycleTiming("memRead");
    this.enqueueStep(() => this.pins({ addr: clamp16(addr()), mreq: true, rd: true }));
    this.enqueueStep(
      () => this.pins({ addr: clamp16(addr()), mreq: true, rd: true }),
      void 0,
      cycle.waitSamplePhases.includes(2)
    );
    this.enqueueStep(() => this.pins({ addr: clamp16(addr()), mreq: true, rd: true }), (input) => {
      target(clamp8(input.data));
    });
    this.enqueueIdle(cycle.idleTailTStates);
    this.endCycle();
  }
  enqueueWriteMem(addr, value) {
    const cycle = this.getCycleTiming("memWrite");
    this.enqueueStep(() => this.pins({ addr: clamp16(addr()), mreq: true, dataOut: clamp8(value()) }));
    this.enqueueStep(
      () => this.pins({ addr: clamp16(addr()), mreq: true, wr: true, dataOut: clamp8(value()) }),
      void 0,
      cycle.waitSamplePhases.includes(2)
    );
    this.enqueueStep(() => this.pins({ addr: clamp16(addr()), mreq: true, wr: true, dataOut: clamp8(value()) }));
    this.enqueueIdle(cycle.idleTailTStates);
    this.endCycle();
  }
  enqueueReadIo(port, target) {
    const cycle = this.getCycleTiming("ioRead");
    const pins = () => this.pins({ addr: clamp16(port()), iorq: true, rd: true });
    this.enqueueStep(pins);
    this.enqueueStep(pins);
    this.enqueueStep(pins, void 0, cycle.waitSamplePhases.includes(3));
    this.enqueueStep(pins, (input) => {
      target(clamp8(input.data));
    });
    this.endCycle();
  }
  enqueueWriteIo(port, value) {
    const cycle = this.getCycleTiming("ioWrite");
    const pins = () => this.pins({ addr: clamp16(port()), iorq: true, wr: true, dataOut: clamp8(value()) });
    this.enqueueStep(() => this.pins({ addr: clamp16(port()), iorq: true, dataOut: clamp8(value()) }));
    this.enqueueStep(pins);
    this.enqueueStep(pins, void 0, cycle.waitSamplePhases.includes(3));
    this.enqueueStep(pins);
    this.endCycle();
  }
  enqueueFetchOpcode(target) {
    const cycle = this.getCycleTiming("fetchOpcode");
    this.enqueueStep(() => this.pins({ addr: this.regs.pc, m1: true, mreq: true, rd: true }));
    this.enqueueStep(
      () => this.pins({ addr: this.regs.pc, m1: true, mreq: true, rd: true }),
      void 0,
      cycle.waitSamplePhases.includes(2)
    );
    this.enqueueStep(() => this.pins({ addr: this.regs.pc, m1: true, mreq: true, rd: true }), (input) => {
      const opcode = clamp8(input.data);
      this.bumpR();
      this.regs.pc = clamp16(this.regs.pc + 1);
      target(opcode);
    });
    this.enqueueStep(
      () => this.pins({
        addr: (this.regs.i << 8 | this.regs.r & 127) & 65535,
        m1: true,
        mreq: true,
        rfsh: true
      })
    );
    this.enqueueIdle(cycle.idleTailTStates);
    this.endCycle();
  }
  enqueueIntAckFetch(target) {
    this.enqueueStep(() => this.pins({ addr: this.regs.pc, m1: true }));
    this.enqueueStep(() => this.pins({ addr: this.regs.pc, m1: true, iorq: true }));
    this.enqueueStep(() => this.pins({ addr: this.regs.pc, m1: true, iorq: true }));
    this.enqueueStep(
      () => this.pins({ addr: this.regs.pc, m1: true, iorq: true }),
      void 0,
      this.getCycleTiming("intAck").waitSamplePhases.includes(4)
    );
    this.enqueueStep(() => this.pins({ addr: this.regs.pc, m1: true, iorq: true }), (input) => {
      this.bumpR();
      target(clamp8(input.data));
    });
    this.enqueueStep(() => this.pins({ addr: this.regs.i << 8 | this.regs.r, mreq: true, rfsh: true }));
    this.endCycle();
  }
  enqueuePushWord(value, extraState = true) {
    let word = 0;
    let address = 0;
    if (extraState) this.enqueueIdle(1);
    this.enqueueEffect(() => {
      word = clamp16(value());
      address = clamp16(this.regs.sp - 1);
    });
    this.enqueueWriteMem(() => address, () => word >>> 8 & 255);
    this.enqueueEffect(() => {
      this.regs.sp = address;
      address = clamp16(address - 1);
    });
    this.enqueueWriteMem(() => address, () => word & 255);
    this.enqueueEffect(() => {
      this.regs.sp = address;
    });
  }
  enqueuePopWord(target) {
    let low = 0;
    this.enqueueReadMem(() => this.regs.sp, (value) => {
      low = value;
      this.regs.sp = clamp16(this.regs.sp + 1);
    });
    this.enqueueReadMem(() => this.regs.sp, (high) => {
      this.regs.sp = clamp16(this.regs.sp + 1);
      target(high << 8 | low);
    });
  }
  scheduleNextInstruction() {
    if (this.pendingNmi) {
      this.scheduleNmi();
      return;
    }
    const interruptDeferred = this.deferInterruptAcceptance;
    if (this.deferInterruptAcceptance) {
      this.deferInterruptAcceptance = false;
    }
    if (!interruptDeferred && this.pendingInt && this.iff1) {
      this.scheduleMaskableInterrupt();
      return;
    }
    if (this.halted) {
      this.scheduleHaltCycle();
      return;
    }
    this.enqueueFetchOpcode((opcode) => {
      this.decodeByTimingDefinition("base", opcode, "HL");
    });
  }
  scheduleHaltCycle() {
    this.enqueueHaltBusCycle();
  }
  enqueueHaltBusCycle() {
    const cycle = this.getCycleTiming("haltFetch");
    this.enqueueStep(() => this.pins({ addr: this.regs.pc, m1: true, mreq: true, rd: true }));
    this.enqueueStep(
      () => this.pins({ addr: this.regs.pc, m1: true, mreq: true, rd: true }),
      void 0,
      cycle.waitSamplePhases.includes(2)
    );
    this.enqueueStep(
      () => this.pins({ addr: this.regs.pc, m1: true, mreq: true, rd: true }),
      () => {
        this.bumpR();
      }
    );
    this.enqueueStep(
      () => this.pins({
        addr: (this.regs.i << 8 | this.regs.r & 127) & 65535,
        m1: true,
        mreq: true,
        rfsh: true
      })
    );
    this.enqueueIdle(cycle.idleTailTStates);
    this.endCycle();
  }
  scheduleNmi() {
    this.pendingNmi = false;
    this.halted = false;
    this.iff1 = false;
    this.enqueueHaltBusCycle();
    this.enqueueIdle(1);
    this.enqueuePushWord(() => this.regs.pc, false);
    this.enqueueEffect(() => {
      this.regs.pc = 102;
    });
  }
  scheduleMaskableInterrupt() {
    this.pendingInt = false;
    this.pendingIntDataBus = void 0;
    this.halted = false;
    this.iff1 = false;
    this.iff2 = false;
    if (this.im === 0) {
      this.enqueueIntAckFetch((opcode) => {
        this.decodeByTimingDefinition("base", opcode, "HL");
      });
      return;
    }
    let dataBus = 255;
    this.enqueueIntAckFetch((sampled) => {
      dataBus = sampled;
    });
    this.enqueueIdle(1);
    this.enqueuePushWord(() => this.regs.pc, false);
    if (this.im === 2) {
      let low = 0;
      this.enqueueReadMem(() => (this.regs.i << 8 | dataBus) & 65534, (value) => {
        low = value;
      });
      this.enqueueReadMem(() => ((this.regs.i << 8 | dataBus) & 65534) + 1 & 65535, (high) => {
        this.regs.pc = high << 8 | low;
      });
    } else {
      this.enqueueEffect(() => {
        this.regs.pc = 56;
      });
    }
  }
  getCycleTiming(kind) {
    return this.activeTiming.cycles[kind];
  }
  decodeByTimingDefinition(space, opcode, indexMode, displacement = 0) {
    this.activeTiming = getTimingDefinition(space, opcode);
    if (space === "cb" || space === "ddcb" || space === "fdcb") {
      this.decodeCB(opcode, indexMode, displacement);
      return;
    }
    if (space === "ed") {
      this.decodeED(opcode);
      return;
    }
    this.decodeOpcode(opcode, indexMode);
  }
  decodeOpcode(opcode, indexMode) {
    const rstVector = RST_VECTOR_BY_OPCODE.get(opcode);
    if (rstVector !== void 0) {
      this.enqueuePushWord(() => this.regs.pc);
      this.enqueueEffect(() => {
        this.regs.pc = rstVector;
      });
      return;
    }
    if ((opcode & 199) === 6) {
      this.decodeLdRImmediate(opcode, indexMode);
      return;
    }
    if ((opcode & 199) === 4) {
      this.decodeIncReg(opcode, indexMode);
      return;
    }
    if ((opcode & 199) === 5) {
      this.decodeDecReg(opcode, indexMode);
      return;
    }
    if ((opcode & 192) === 64 && opcode !== 118) {
      this.decodeLdRegReg(opcode, indexMode);
      return;
    }
    if ((opcode & 192) === 128) {
      this.decodeAluReg(opcode, indexMode);
      return;
    }
    switch (opcode) {
      case 0:
        return;
      case 118:
        this.enqueueEffect(() => {
          this.halted = true;
        });
        return;
      case 221:
        this.enqueueFetchOpcode((next) => {
          this.decodeByTimingDefinition("dd", next, "IX");
        });
        return;
      case 253:
        this.enqueueFetchOpcode((next) => {
          this.decodeByTimingDefinition("fd", next, "IY");
        });
        return;
      case 237:
        this.enqueueFetchOpcode((next) => {
          this.decodeByTimingDefinition("ed", next, "HL");
        });
        return;
      case 203:
        if (indexMode === "HL") {
          this.enqueueFetchOpcode((next) => {
            this.decodeByTimingDefinition("cb", next, "HL");
          });
          return;
        }
        this.decodeIndexedCB(indexMode);
        return;
      case 1:
        this.decodeLdPairImmediate("BC");
        return;
      case 2:
        this.enqueueWriteMem(() => this.getPair("BC"), () => this.regs.a);
        return;
      case 3:
        this.decodeIncPair("BC");
        return;
      case 7:
        this.enqueueEffect(() => {
          const carry = this.regs.a >>> 7 & 1;
          this.regs.a = clamp8(this.regs.a << 1 | carry);
          this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV) | this.regs.a & (FLAG_X | FLAG_Y) | (carry ? FLAG_C : 0);
        });
        return;
      case 8:
        this.enqueueEffect(() => {
          const a = this.regs.a;
          const f = this.regs.f;
          this.regs.a = this.shadowRegs.a;
          this.regs.f = this.shadowRegs.f;
          this.shadowRegs.a = a;
          this.shadowRegs.f = f;
        });
        return;
      case 9:
        this.decodeAddHlPair(indexMode, "BC");
        return;
      case 10:
        this.enqueueReadMem(() => this.getPair("BC"), (value) => {
          this.regs.a = value;
        });
        return;
      case 11:
        this.decodeDecPair("BC");
        return;
      case 15:
        this.enqueueEffect(() => {
          const carry = this.regs.a & 1;
          this.regs.a = clamp8(this.regs.a >>> 1 | carry << 7);
          this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV) | this.regs.a & (FLAG_X | FLAG_Y) | (carry ? FLAG_C : 0);
        });
        return;
      case 16:
        this.decodeDjnz();
        return;
      case 17:
        this.decodeLdPairImmediate("DE");
        return;
      case 18:
        this.enqueueWriteMem(() => this.getPair("DE"), () => this.regs.a);
        return;
      case 19:
        this.decodeIncPair("DE");
        return;
      case 23:
        this.enqueueEffect(() => {
          const carryIn = (this.regs.f & FLAG_C) !== 0 ? 1 : 0;
          const carryOut = this.regs.a >>> 7 & 1;
          this.regs.a = clamp8(this.regs.a << 1 | carryIn);
          this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV) | this.regs.a & (FLAG_X | FLAG_Y) | (carryOut ? FLAG_C : 0);
        });
        return;
      case 25:
        this.decodeAddHlPair(indexMode, "DE");
        return;
      case 26:
        this.enqueueReadMem(() => this.getPair("DE"), (value) => {
          this.regs.a = value;
        });
        return;
      case 27:
        this.decodeDecPair("DE");
        return;
      case 31:
        this.enqueueEffect(() => {
          const carryIn = (this.regs.f & FLAG_C) !== 0 ? 1 : 0;
          const carryOut = this.regs.a & 1;
          this.regs.a = clamp8(this.regs.a >>> 1 | carryIn << 7);
          this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV) | this.regs.a & (FLAG_X | FLAG_Y) | (carryOut ? FLAG_C : 0);
        });
        return;
      case 33:
        this.decodeLdPairImmediate(indexMode === "HL" ? "HL" : indexMode);
        return;
      case 34:
        this.decodeLdAbsoluteFromPair(indexMode === "HL" ? "HL" : indexMode);
        return;
      case 49:
        this.decodeLdPairImmediate("SP");
        return;
      case 39:
        this.enqueueEffect(() => {
          this.regs.a = this.applyDaa(this.regs.a);
        });
        return;
      case 41:
        this.decodeAddHlPair(indexMode, indexMode === "HL" ? "HL" : indexMode);
        return;
      case 42:
        this.decodeLdPairFromAbsolute(indexMode === "HL" ? "HL" : indexMode);
        return;
      case 47:
        this.enqueueEffect(() => {
          this.regs.a = clamp8(~this.regs.a);
          this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV | FLAG_C) | FLAG_H | FLAG_N | this.regs.a & (FLAG_X | FLAG_Y);
        });
        return;
      case 51:
        this.decodeIncPair("SP");
        return;
      case 55:
        this.enqueueEffect(() => {
          this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV) | this.regs.a & (FLAG_X | FLAG_Y) | FLAG_C;
        });
        return;
      case 57:
        this.decodeAddHlPair(indexMode, "SP");
        return;
      case 59:
        this.decodeDecPair("SP");
        return;
      case 63:
        this.enqueueEffect(() => {
          const carry = (this.regs.f & FLAG_C) !== 0;
          this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV) | this.regs.a & (FLAG_X | FLAG_Y) | (carry ? FLAG_H : 0) | (carry ? 0 : FLAG_C);
        });
        return;
      case 35:
        this.enqueueIdle(2);
        this.enqueueEffect(() => {
          const value = clamp16(this.getPair(indexMode === "HL" ? "HL" : indexMode) + 1);
          this.setPair(indexMode === "HL" ? "HL" : indexMode, value);
        });
        return;
      case 43:
        this.enqueueIdle(2);
        this.enqueueEffect(() => {
          const value = clamp16(this.getPair(indexMode === "HL" ? "HL" : indexMode) - 1);
          this.setPair(indexMode === "HL" ? "HL" : indexMode, value);
        });
        return;
      case 58:
        this.decodeLdAFromAbsolute();
        return;
      case 50:
        this.decodeLdAbsoluteFromA();
        return;
      case 126:
        this.decodeLdAFromPointer(indexMode);
        return;
      case 119:
        this.decodeLdPointerFromA(indexMode);
        return;
      case 54:
        this.decodeLdPointerImmediate(indexMode);
        return;
      case 62:
        this.enqueueReadPc((value) => {
          this.regs.a = value;
        });
        return;
      case 175:
        this.enqueueEffect(() => {
          this.regs.a = 0;
          this.regs.f = FLAG_Z | FLAG_PV;
        });
        return;
      case 183:
        this.enqueueEffect(() => {
          const value = this.regs.a;
          this.regs.f = this.getSzxyParityFlags(value);
        });
        return;
      case 227:
        this.decodeExSpWithPair(indexMode === "HL" ? "HL" : indexMode);
        return;
      case 198:
        this.enqueueReadPc((value) => {
          this.addToA(value, false);
        });
        return;
      case 206:
        this.enqueueReadPc((value) => {
          this.addToA(value, (this.regs.f & FLAG_C) !== 0);
        });
        return;
      case 214:
        this.enqueueReadPc((value) => {
          this.subFromA(value, false);
        });
        return;
      case 222:
        this.enqueueReadPc((value) => {
          this.subFromA(value, (this.regs.f & FLAG_C) !== 0);
        });
        return;
      case 254:
        this.enqueueReadPc((value) => {
          this.compareWithA(value);
        });
        return;
      case 24:
        this.decodeJr(true);
        return;
      case 32:
        this.decodeJr((this.regs.f & FLAG_Z) === 0);
        return;
      case 40:
        this.decodeJr((this.regs.f & FLAG_Z) !== 0);
        return;
      case 48:
        this.decodeJr((this.regs.f & FLAG_C) === 0);
        return;
      case 56:
        this.decodeJr((this.regs.f & FLAG_C) !== 0);
        return;
      case 195:
        this.decodeJp(true);
        return;
      case 194:
        this.decodeJp((this.regs.f & FLAG_Z) === 0);
        return;
      case 202:
        this.decodeJp((this.regs.f & FLAG_Z) !== 0);
        return;
      case 210:
        this.decodeJp((this.regs.f & FLAG_C) === 0);
        return;
      case 218:
        this.decodeJp((this.regs.f & FLAG_C) !== 0);
        return;
      case 226:
        this.decodeJp((this.regs.f & FLAG_PV) === 0);
        return;
      case 234:
        this.decodeJp((this.regs.f & FLAG_PV) !== 0);
        return;
      case 242:
        this.decodeJp((this.regs.f & FLAG_S) === 0);
        return;
      case 250:
        this.decodeJp((this.regs.f & FLAG_S) !== 0);
        return;
      case 205:
        this.decodeCall(true);
        return;
      case 196:
        this.decodeCall((this.regs.f & FLAG_Z) === 0);
        return;
      case 204:
        this.decodeCall((this.regs.f & FLAG_Z) !== 0);
        return;
      case 212:
        this.decodeCall((this.regs.f & FLAG_C) === 0);
        return;
      case 220:
        this.decodeCall((this.regs.f & FLAG_C) !== 0);
        return;
      case 228:
        this.decodeCall((this.regs.f & FLAG_PV) === 0);
        return;
      case 236:
        this.decodeCall((this.regs.f & FLAG_PV) !== 0);
        return;
      case 244:
        this.decodeCall((this.regs.f & FLAG_S) === 0);
        return;
      case 252:
        this.decodeCall((this.regs.f & FLAG_S) !== 0);
        return;
      case 201:
        this.enqueuePopWord((word) => {
          this.regs.pc = word;
        });
        return;
      case 192:
        this.decodeRet((this.regs.f & FLAG_Z) === 0);
        return;
      case 200:
        this.decodeRet((this.regs.f & FLAG_Z) !== 0);
        return;
      case 208:
        this.decodeRet((this.regs.f & FLAG_C) === 0);
        return;
      case 216:
        this.decodeRet((this.regs.f & FLAG_C) !== 0);
        return;
      case 224:
        this.decodeRet((this.regs.f & FLAG_PV) === 0);
        return;
      case 232:
        this.decodeRet((this.regs.f & FLAG_PV) !== 0);
        return;
      case 240:
        this.decodeRet((this.regs.f & FLAG_S) === 0);
        return;
      case 248:
        this.decodeRet((this.regs.f & FLAG_S) !== 0);
        return;
      case 217:
        this.enqueueEffect(() => {
          const b = this.regs.b;
          const c = this.regs.c;
          const d = this.regs.d;
          const e = this.regs.e;
          const h = this.regs.h;
          const l = this.regs.l;
          this.regs.b = this.shadowRegs.b;
          this.regs.c = this.shadowRegs.c;
          this.regs.d = this.shadowRegs.d;
          this.regs.e = this.shadowRegs.e;
          this.regs.h = this.shadowRegs.h;
          this.regs.l = this.shadowRegs.l;
          this.shadowRegs.b = b;
          this.shadowRegs.c = c;
          this.shadowRegs.d = d;
          this.shadowRegs.e = e;
          this.shadowRegs.h = h;
          this.shadowRegs.l = l;
        });
        return;
      case 197:
        this.enqueuePushWord(() => this.getPair("BC"));
        return;
      case 213:
        this.enqueuePushWord(() => this.getPair("DE"));
        return;
      case 229:
        this.enqueuePushWord(() => this.getPair(indexMode === "HL" ? "HL" : indexMode));
        return;
      case 245:
        this.enqueuePushWord(() => this.getPair("AF"));
        return;
      case 193:
        this.enqueuePopWord((word) => {
          this.setPair("BC", word);
        });
        return;
      case 209:
        this.enqueuePopWord((word) => {
          this.setPair("DE", word);
        });
        return;
      case 225:
        this.enqueuePopWord((word) => {
          this.setPair(indexMode === "HL" ? "HL" : indexMode, word);
        });
        return;
      case 241:
        this.enqueuePopWord((word) => {
          this.setPair("AF", word);
        });
        return;
      case 219:
        this.decodeInAImmediate();
        return;
      case 211:
        this.decodeOutImmediateA();
        return;
      case 243:
        this.enqueueEffect(() => {
          this.iff1 = false;
          this.iff2 = false;
        });
        return;
      case 251:
        this.enqueueEffect(() => {
          this.iff1 = true;
          this.iff2 = true;
          this.deferInterruptAcceptance = true;
        });
        return;
      case 235:
        this.enqueueEffect(() => {
          const de = this.getPair("DE");
          const hl = this.getPair(indexMode === "HL" ? "HL" : indexMode);
          this.setPair("DE", hl);
          this.setPair(indexMode === "HL" ? "HL" : indexMode, de);
        });
        return;
      case 230:
        this.enqueueReadPc((value) => {
          this.applyAlu8ToA("AND", value);
        });
        return;
      case 233:
        this.enqueueEffect(() => {
          this.regs.pc = this.getPair(indexMode === "HL" ? "HL" : indexMode);
        });
        return;
      case 238:
        this.enqueueReadPc((value) => {
          this.applyAlu8ToA("XOR", value);
        });
        return;
      case 246:
        this.enqueueReadPc((value) => {
          this.applyAlu8ToA("OR", value);
        });
        return;
      case 249:
        this.enqueueIdle(2);
        this.enqueueEffect(() => {
          this.regs.sp = this.getPair(indexMode === "HL" ? "HL" : indexMode);
        });
        return;
      default:
        return;
    }
  }
  decodeLdRImmediate(opcode, indexMode) {
    const regCode = opcode >>> 3 & 7;
    if (regCode === 6) {
      this.decodeLdPointerImmediate(indexMode);
      return;
    }
    this.enqueueReadPc((value) => {
      this.setRegByCode(regCode, value, indexMode);
    });
  }
  decodeLdRegReg(opcode, indexMode) {
    const dstCode = opcode >>> 3 & 7;
    const srcCode = opcode & 7;
    let displacement = 0;
    if (indexMode !== "HL" && (dstCode === 6 || srcCode === 6)) {
      this.enqueueReadPc((value) => {
        displacement = signExtend8(value);
      });
      this.enqueueIdle(5, false);
    }
    const ptrAddr = () => {
      if (indexMode === "HL") {
        return this.getPair("HL");
      }
      return clamp16(this.getPair(indexMode) + displacement);
    };
    if (dstCode === 6) {
      if (srcCode === 6) {
        return;
      }
      this.enqueueWriteMem(ptrAddr, () => this.getRegByCode(srcCode, "HL"));
      return;
    }
    if (srcCode === 6) {
      this.enqueueReadMem(ptrAddr, (value) => {
        this.setRegByCode(dstCode, value, "HL");
      });
      return;
    }
    this.enqueueEffect(() => {
      this.setRegByCode(dstCode, this.getRegByCode(srcCode, indexMode), indexMode);
    });
  }
  decodeAluReg(opcode, indexMode) {
    const opGroup = opcode >>> 3 & 7;
    const srcCode = opcode & 7;
    const opByGroup = ["ADD", "ADC", "SUB", "SBC", "AND", "XOR", "OR", "CP"];
    const op = opByGroup[opGroup] ?? "ADD";
    if (srcCode === 6) {
      if (indexMode === "HL") {
        this.enqueueReadMem(() => this.getPair("HL"), (value) => {
          this.applyAlu8ToA(op, value);
        });
        return;
      }
      let displacement = 0;
      this.enqueueReadPc((value) => {
        displacement = signExtend8(value);
      });
      this.enqueueIdle(5, false);
      this.enqueueReadMem(() => clamp16(this.getPair(indexMode) + displacement), (value) => {
        this.applyAlu8ToA(op, value);
      });
      return;
    }
    this.enqueueEffect(() => {
      this.applyAlu8ToA(op, this.getRegByCode(srcCode, indexMode));
    });
  }
  decodeIncPair(pair) {
    this.enqueueIdle(2);
    this.enqueueEffect(() => {
      this.setPair(pair, clamp16(this.getPair(pair) + 1));
    });
  }
  decodeDecPair(pair) {
    this.enqueueIdle(2);
    this.enqueueEffect(() => {
      this.setPair(pair, clamp16(this.getPair(pair) - 1));
    });
  }
  decodeAddHlPair(indexMode, rhs) {
    this.enqueueIdle(4, false);
    this.enqueueIdle(3, false);
    this.enqueueEffect(() => {
      const lhsName = indexMode === "HL" ? "HL" : indexMode;
      const lhs = this.getPair(lhsName);
      const right = this.getPair(rhs);
      const sum = lhs + right;
      const result = clamp16(sum);
      this.setPair(lhsName, result);
      this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_PV) | result >>> 8 & (FLAG_X | FLAG_Y) | (((lhs & 4095) + (right & 4095) & 4096) !== 0 ? FLAG_H : 0) | (sum > 65535 ? FLAG_C : 0);
    });
  }
  decodeLdAbsoluteFromPair(source) {
    let lowAddr = 0;
    let highAddr = 0;
    this.enqueueReadPc((value) => {
      lowAddr = value;
    });
    this.enqueueReadPc((value) => {
      highAddr = value;
    });
    this.enqueueWriteMem(() => highAddr << 8 | lowAddr, () => this.getPair(source) & 255);
    this.enqueueWriteMem(() => clamp16((highAddr << 8 | lowAddr) + 1), () => this.getPair(source) >>> 8 & 255);
  }
  decodeLdPairFromAbsolute(target) {
    let lowAddr = 0;
    let highAddr = 0;
    let low = 0;
    let high = 0;
    this.enqueueReadPc((value) => {
      lowAddr = value;
    });
    this.enqueueReadPc((value) => {
      highAddr = value;
    });
    this.enqueueReadMem(() => highAddr << 8 | lowAddr, (value) => {
      low = value;
    });
    this.enqueueReadMem(() => clamp16((highAddr << 8 | lowAddr) + 1), (value) => {
      high = value;
    });
    this.enqueueEffect(() => {
      this.setPair(target, high << 8 | low);
    });
  }
  decodeExSpWithPair(target) {
    let low = 0;
    let high = 0;
    let current = 0;
    this.enqueueReadMem(() => this.regs.sp, (value) => {
      low = value;
    });
    this.enqueueReadMem(() => clamp16(this.regs.sp + 1), (value) => {
      high = value;
    });
    this.enqueueIdle(1);
    this.enqueueEffect(() => {
      current = this.getPair(target);
      this.setPair(target, high << 8 | low);
    });
    this.enqueueWriteMem(() => clamp16(this.regs.sp + 1), () => current >>> 8 & 255);
    this.enqueueWriteMem(() => this.regs.sp, () => current & 255);
    this.enqueueIdle(2);
  }
  decodeDjnz() {
    this.enqueueIdle(1);
    this.enqueueReadPc((rawOffset) => {
      this.regs.b = clamp8(this.regs.b - 1);
      if (this.regs.b === 0) {
        return;
      }
      this.enqueueIdle(5, false);
      this.enqueueEffect(() => {
        this.regs.pc = clamp16(this.regs.pc + signExtend8(rawOffset));
      });
    });
  }
  decodeIncReg(opcode, indexMode) {
    const regCode = opcode >>> 3 & 7;
    if (regCode === 6) {
      this.decodeIncPointer(indexMode);
      return;
    }
    this.enqueueEffect(() => {
      const before = this.getRegByCode(regCode, indexMode);
      const after = clamp8(before + 1);
      this.setRegByCode(regCode, after, indexMode);
      this.updateFlagsForIncDec(before, after, false);
    });
  }
  decodeDecReg(opcode, indexMode) {
    const regCode = opcode >>> 3 & 7;
    if (regCode === 6) {
      this.decodeDecPointer(indexMode);
      return;
    }
    this.enqueueEffect(() => {
      const before = this.getRegByCode(regCode, indexMode);
      const after = clamp8(before - 1);
      this.setRegByCode(regCode, after, indexMode);
      this.updateFlagsForIncDec(before, after, true);
    });
  }
  decodeLdPairImmediate(target) {
    let low = 0;
    let high = 0;
    this.enqueueReadPc((value) => {
      low = value;
    });
    this.enqueueReadPc((value) => {
      high = value;
    });
    this.enqueueEffect(() => {
      this.setPair(target, high << 8 | low);
    });
  }
  decodeLdAFromAbsolute() {
    let low = 0;
    let high = 0;
    this.enqueueReadPc((value) => {
      low = value;
    });
    this.enqueueReadPc((value) => {
      high = value;
    });
    this.enqueueReadMem(() => high << 8 | low, (value) => {
      this.regs.a = value;
    });
  }
  decodeLdAbsoluteFromA() {
    let low = 0;
    let high = 0;
    this.enqueueReadPc((value) => {
      low = value;
    });
    this.enqueueReadPc((value) => {
      high = value;
    });
    this.enqueueWriteMem(() => high << 8 | low, () => this.regs.a);
  }
  decodeLdAFromPointer(indexMode) {
    if (indexMode === "HL") {
      this.enqueueReadMem(() => this.getPair("HL"), (value) => {
        this.regs.a = value;
      });
      return;
    }
    let displacement = 0;
    this.enqueueReadPc((value) => {
      displacement = signExtend8(value);
    });
    this.enqueueIdle(5, false);
    this.enqueueReadMem(() => clamp16(this.getPair(indexMode) + displacement), (value) => {
      this.regs.a = value;
    });
  }
  decodeLdPointerFromA(indexMode) {
    if (indexMode === "HL") {
      this.enqueueWriteMem(() => this.getPair("HL"), () => this.regs.a);
      return;
    }
    let displacement = 0;
    this.enqueueReadPc((value) => {
      displacement = signExtend8(value);
    });
    this.enqueueIdle(5, false);
    this.enqueueWriteMem(() => clamp16(this.getPair(indexMode) + displacement), () => this.regs.a);
  }
  decodeLdPointerImmediate(indexMode) {
    let displacement = 0;
    let immediate = 0;
    if (indexMode !== "HL") {
      this.enqueueReadPc((value) => {
        displacement = signExtend8(value);
      });
    }
    this.enqueueReadPc((value) => {
      immediate = value;
    });
    if (indexMode !== "HL") this.enqueueIdle(2);
    this.enqueueWriteMem(
      () => {
        if (indexMode === "HL") {
          return this.getPair("HL");
        }
        return clamp16(this.getPair(indexMode) + displacement);
      },
      () => immediate
    );
  }
  decodeIncPointer(indexMode) {
    let displacement = 0;
    let value = 0;
    if (indexMode !== "HL") {
      this.enqueueReadPc((v) => {
        displacement = signExtend8(v);
      });
      this.enqueueIdle(5, false);
    }
    const addr = () => {
      if (indexMode === "HL") {
        return this.getPair("HL");
      }
      return clamp16(this.getPair(indexMode) + displacement);
    };
    this.enqueueReadMem(addr, (v) => {
      value = v;
    });
    this.enqueueIdle(1);
    this.enqueueEffect(() => {
      const before = value;
      value = clamp8(value + 1);
      this.updateFlagsForIncDec(before, value, false);
    });
    this.enqueueWriteMem(addr, () => value);
  }
  decodeDecPointer(indexMode) {
    let displacement = 0;
    let value = 0;
    if (indexMode !== "HL") {
      this.enqueueReadPc((v) => {
        displacement = signExtend8(v);
      });
      this.enqueueIdle(5, false);
    }
    const addr = () => {
      if (indexMode === "HL") {
        return this.getPair("HL");
      }
      return clamp16(this.getPair(indexMode) + displacement);
    };
    this.enqueueReadMem(addr, (v) => {
      value = v;
    });
    this.enqueueIdle(1);
    this.enqueueEffect(() => {
      const before = value;
      value = clamp8(value - 1);
      this.updateFlagsForIncDec(before, value, true);
    });
    this.enqueueWriteMem(addr, () => value);
  }
  decodeJr(takeBranch) {
    this.enqueueReadPc((rawOffset) => {
      if (!takeBranch) {
        return;
      }
      this.enqueueIdle(5, false);
      this.enqueueEffect(() => {
        this.regs.pc = clamp16(this.regs.pc + signExtend8(rawOffset));
      });
    });
  }
  decodeJp(takeBranch) {
    let low = 0;
    let high = 0;
    this.enqueueReadPc((value) => {
      low = value;
    });
    this.enqueueReadPc((value) => {
      high = value;
    });
    if (!takeBranch) {
      return;
    }
    this.enqueueEffect(() => {
      this.regs.pc = high << 8 | low;
    });
  }
  decodeCall(takeBranch) {
    let low = 0;
    let high = 0;
    this.enqueueReadPc((value) => {
      low = value;
    });
    this.enqueueReadPc((value) => {
      high = value;
    });
    if (!takeBranch) {
      return;
    }
    this.enqueuePushWord(() => this.regs.pc);
    this.enqueueEffect(() => {
      this.regs.pc = high << 8 | low;
    });
  }
  decodeRet(takeBranch) {
    this.enqueueIdle(1);
    if (!takeBranch) {
      return;
    }
    this.enqueuePopWord((word) => {
      this.regs.pc = word;
    });
  }
  decodeInAImmediate() {
    let port = 0;
    let value = 0;
    this.enqueueReadPc((v) => {
      port = v;
    });
    this.enqueueReadIo(() => this.regs.a << 8 | port, (v) => {
      value = v;
    });
    this.enqueueEffect(() => {
      this.regs.a = value;
    });
  }
  decodeOutImmediateA() {
    let port = 0;
    this.enqueueReadPc((v) => {
      port = v;
    });
    this.enqueueWriteIo(() => this.regs.a << 8 | port, () => this.regs.a);
  }
  decodeIndexedCB(indexMode) {
    let displacement = 0;
    this.enqueueReadPc((value) => {
      displacement = signExtend8(value);
    });
    this.enqueueReadPc((opcode) => {
      this.enqueueIdle(2);
      this.decodeByTimingDefinition(indexMode === "IX" ? "ddcb" : "fdcb", opcode, indexMode, displacement);
    });
  }
  decodeCB(opcode, indexMode, displacement) {
    const opGroup = opcode >>> 6;
    const bitIndex = opcode >>> 3 & 7;
    const regCode = opcode & 7;
    const readTarget = (target) => {
      if (regCode === 6) {
        const addr = this.getCbAddress(indexMode, displacement);
        this.enqueueReadMem(() => addr, target);
        this.enqueueIdle(1);
        return;
      }
      this.enqueueEffect(() => {
        target(this.getRegByCode(regCode, indexMode));
      });
    };
    const writeTarget = (value) => {
      if (regCode === 6) {
        const addr = this.getCbAddress(indexMode, displacement);
        this.enqueueWriteMem(() => addr, value);
        return;
      }
      this.enqueueEffect(() => {
        this.setRegByCode(regCode, value(), indexMode);
      });
    };
    if (opGroup === 1) {
      readTarget((value) => {
        const bit = value >>> bitIndex & 1;
        this.regs.f = this.regs.f & FLAG_C | FLAG_H | (bit === 0 ? FLAG_Z | FLAG_PV : 0) | (bitIndex === 7 && bit === 1 ? FLAG_S : 0) | value & (FLAG_X | FLAG_Y);
      });
      return;
    }
    if (opGroup === 2 || opGroup === 3) {
      let readValue = 0;
      readTarget((value) => {
        readValue = value;
      });
      writeTarget(() => {
        const mask = 1 << bitIndex;
        return opGroup === 2 ? readValue & ~mask : readValue | mask;
      });
      return;
    }
    if ((opcode & 248) === 0) {
      this.decodeRotateTarget(readTarget, writeTarget, "RLC");
      return;
    }
    if ((opcode & 248) === 16) {
      this.decodeRotateTarget(readTarget, writeTarget, "RL");
      return;
    }
    if ((opcode & 248) === 8) {
      this.decodeRotateTarget(readTarget, writeTarget, "RRC");
      return;
    }
    if ((opcode & 248) === 24) {
      this.decodeRotateTarget(readTarget, writeTarget, "RR");
      return;
    }
    if ((opcode & 248) === 32) {
      this.decodeRotateTarget(readTarget, writeTarget, "SLA");
      return;
    }
    if ((opcode & 248) === 40) {
      this.decodeRotateTarget(readTarget, writeTarget, "SRA");
      return;
    }
    if ((opcode & 248) === 48) {
      this.decodeRotateTarget(readTarget, writeTarget, "SLL");
      return;
    }
    if ((opcode & 248) === 56) {
      this.decodeRotateTarget(readTarget, writeTarget, "SRL");
      return;
    }
  }
  decodeRotateTarget(readTarget, writeTarget, op) {
    let readValue = 0;
    let result = 0;
    readTarget((value) => {
      readValue = value;
    });
    this.enqueueEffect(() => {
      result = this.rotate8(readValue, op);
    });
    writeTarget(() => result);
  }
  decodeED(opcode) {
    const isNegAlias = opcode === 68 || opcode === 76 || opcode === 84 || opcode === 92 || opcode === 100 || opcode === 108 || opcode === 116 || opcode === 124;
    if (isNegAlias) {
      this.enqueueEffect(() => {
        const value = this.regs.a;
        const result = clamp8(0 - value);
        this.regs.a = result;
        this.regs.f = FLAG_N | result & (FLAG_S | FLAG_X | FLAG_Y) | (result === 0 ? FLAG_Z : 0) | (value !== 0 ? FLAG_C : 0) | (value === 128 ? FLAG_PV : 0) | ((value & 15) !== 0 ? FLAG_H : 0);
      });
      return;
    }
    const isRetnAlias = opcode === 69 || opcode === 85 || opcode === 93 || opcode === 101 || opcode === 109 || opcode === 117 || opcode === 125;
    if (isRetnAlias) {
      this.enqueuePopWord((word) => {
        this.regs.pc = word;
        this.iff1 = this.iff2;
      });
      return;
    }
    if ((opcode & 199) === 64) {
      this.decodeEdInFromC(opcode);
      return;
    }
    if ((opcode & 199) === 65) {
      this.decodeEdOutToC(opcode);
      return;
    }
    if ((opcode & 207) === 66) {
      this.decodeEdSbcHlPair(opcode);
      return;
    }
    if ((opcode & 207) === 74) {
      this.decodeEdAdcHlPair(opcode);
      return;
    }
    if ((opcode & 207) === 67) {
      this.decodeEdLdMemNnPair(opcode);
      return;
    }
    if ((opcode & 207) === 75) {
      this.decodeEdLdPairMemNn(opcode);
      return;
    }
    switch (opcode) {
      case 77:
        this.enqueuePopWord((word) => {
          this.regs.pc = word;
        });
        return;
      case 87:
        this.enqueueIdle(1);
        this.enqueueEffect(() => {
          this.regs.a = this.regs.i;
          this.regs.f = this.regs.f & FLAG_C | this.getSzxyFlags(this.regs.a) | (this.iff2 ? FLAG_PV : 0);
        });
        return;
      case 95:
        this.enqueueIdle(1);
        this.enqueueEffect(() => {
          this.regs.a = this.regs.r;
          this.regs.f = this.regs.f & FLAG_C | this.getSzxyFlags(this.regs.a) | (this.iff2 ? FLAG_PV : 0);
        });
        return;
      case 71:
        this.enqueueIdle(1);
        this.enqueueEffect(() => {
          this.regs.i = this.regs.a;
        });
        return;
      case 79:
        this.enqueueIdle(1);
        this.enqueueEffect(() => {
          this.regs.r = this.regs.a;
        });
        return;
      case 70:
      case 78:
      case 102:
      case 110:
        this.enqueueEffect(() => {
          this.im = 0;
        });
        return;
      case 86:
      case 118:
        this.enqueueEffect(() => {
          this.im = 1;
        });
        return;
      case 94:
      case 126:
        this.enqueueEffect(() => {
          this.im = 2;
        });
        return;
      case 103:
        this.decodeRrd();
        return;
      case 111:
        this.decodeRld();
        return;
      case 160:
        this.decodeBlockTransfer(false, false);
        return;
      case 168:
        this.decodeBlockTransfer(false, true);
        return;
      case 176:
        this.decodeBlockTransfer(true, false);
        return;
      case 184:
        this.decodeBlockTransfer(true, true);
        return;
      case 161:
        this.decodeBlockCompare(false, false);
        return;
      case 169:
        this.decodeBlockCompare(false, true);
        return;
      case 177:
        this.decodeBlockCompare(true, false);
        return;
      case 185:
        this.decodeBlockCompare(true, true);
        return;
      case 162:
        this.decodeBlockIn(false, false);
        return;
      case 170:
        this.decodeBlockIn(false, true);
        return;
      case 178:
        this.decodeBlockIn(true, false);
        return;
      case 186:
        this.decodeBlockIn(true, true);
        return;
      case 163:
        this.decodeBlockOut(false, false);
        return;
      case 171:
        this.decodeBlockOut(false, true);
        return;
      case 179:
        this.decodeBlockOut(true, false);
        return;
      case 187:
        this.decodeBlockOut(true, true);
        return;
      default:
        return;
    }
  }
  decodeEdInFromC(opcode) {
    const regCode = opcode >>> 3 & 7;
    let value = 0;
    this.enqueueReadIo(() => this.getPair("BC"), (v) => {
      value = v;
    });
    this.enqueueEffect(() => {
      if (regCode !== 6) {
        this.setRegByCode(regCode, value, "HL");
      }
      this.regs.f = this.regs.f & FLAG_C | this.getSzxyParityFlags(value);
    });
  }
  decodeEdOutToC(opcode) {
    const regCode = opcode >>> 3 & 7;
    this.enqueueWriteIo(() => this.getPair("BC"), () => {
      if (regCode === 6) {
        return 0;
      }
      return this.getRegByCode(regCode, "HL");
    });
  }
  decodeEdSbcHlPair(opcode) {
    this.enqueueIdle(4, false);
    this.enqueueIdle(3, false);
    this.enqueueEffect(() => {
      const left = this.getPair("HL");
      const right = this.getPair(this.getPairByEdOpcode(opcode));
      const carry = (this.regs.f & FLAG_C) !== 0 ? 1 : 0;
      const result = clamp16(left - right - carry);
      this.setPair("HL", result);
      this.regs.f = FLAG_N | ((result & 32768) !== 0 ? FLAG_S : 0) | (result === 0 ? FLAG_Z : 0) | result >>> 8 & (FLAG_X | FLAG_Y) | (((left ^ right ^ result) & 4096) !== 0 ? FLAG_H : 0) | (((left ^ right) & (left ^ result) & 32768) !== 0 ? FLAG_PV : 0) | (left < right + carry ? FLAG_C : 0);
    });
  }
  decodeEdAdcHlPair(opcode) {
    this.enqueueIdle(4, false);
    this.enqueueIdle(3, false);
    this.enqueueEffect(() => {
      const left = this.getPair("HL");
      const right = this.getPair(this.getPairByEdOpcode(opcode));
      const carry = (this.regs.f & FLAG_C) !== 0 ? 1 : 0;
      const sum = left + right + carry;
      const result = clamp16(sum);
      this.setPair("HL", result);
      this.regs.f = ((result & 32768) !== 0 ? FLAG_S : 0) | (result === 0 ? FLAG_Z : 0) | result >>> 8 & (FLAG_X | FLAG_Y) | (((left & 4095) + (right & 4095) + carry & 4096) !== 0 ? FLAG_H : 0) | ((~(left ^ right) & (left ^ result) & 32768) !== 0 ? FLAG_PV : 0) | (sum > 65535 ? FLAG_C : 0);
    });
  }
  decodeEdLdMemNnPair(opcode) {
    this.decodeLdAbsoluteFromPair(this.getPairByEdOpcode(opcode));
  }
  decodeEdLdPairMemNn(opcode) {
    this.decodeLdPairFromAbsolute(this.getPairByEdOpcode(opcode));
  }
  decodeRrd() {
    let mem = 0;
    this.enqueueReadMem(() => this.getPair("HL"), (value) => {
      mem = value;
    });
    this.enqueueIdle(4, false);
    this.enqueueEffect(() => {
      const aLow = this.regs.a & 15;
      this.regs.a = this.regs.a & 240 | mem & 15;
      mem = (aLow << 4 | mem >>> 4) & 255;
      this.regs.f = this.regs.f & FLAG_C | this.getSzxyParityFlags(this.regs.a);
    });
    this.enqueueWriteMem(() => this.getPair("HL"), () => mem);
  }
  decodeRld() {
    let mem = 0;
    this.enqueueReadMem(() => this.getPair("HL"), (value) => {
      mem = value;
    });
    this.enqueueIdle(4, false);
    this.enqueueEffect(() => {
      const aLow = this.regs.a & 15;
      this.regs.a = this.regs.a & 240 | mem >>> 4;
      mem = (mem << 4 | aLow) & 255;
      this.regs.f = this.regs.f & FLAG_C | this.getSzxyParityFlags(this.regs.a);
    });
    this.enqueueWriteMem(() => this.getPair("HL"), () => mem);
  }
  decodeBlockTransfer(repeat, decrement) {
    let value = 0;
    this.enqueueReadMem(() => this.getPair("HL"), (v) => {
      value = v;
    });
    this.enqueueWriteMem(() => this.getPair("DE"), () => value);
    this.enqueueIdle(2, true);
    this.enqueueEffect(() => {
      const step = decrement ? -1 : 1;
      this.setPair("HL", clamp16(this.getPair("HL") + step));
      this.setPair("DE", clamp16(this.getPair("DE") + step));
      const bc = clamp16(this.getPair("BC") - 1);
      this.setPair("BC", bc);
      this.regs.f = this.regs.f & (FLAG_S | FLAG_Z | FLAG_C) | (bc !== 0 ? FLAG_PV : 0);
      if (repeat && bc !== 0) {
        this.enqueueIdle(5, false);
        this.enqueueEffect(() => {
          this.regs.pc = clamp16(this.regs.pc - 2);
        });
      }
    });
  }
  decodeBlockCompare(repeat, decrement) {
    let value = 0;
    this.enqueueReadMem(() => this.getPair("HL"), (v) => {
      value = v;
    });
    this.enqueueIdle(5, false);
    this.enqueueEffect(() => {
      const result = clamp8(this.regs.a - value);
      const step = decrement ? -1 : 1;
      this.setPair("HL", clamp16(this.getPair("HL") + step));
      const bc = clamp16(this.getPair("BC") - 1);
      this.setPair("BC", bc);
      this.regs.f = this.regs.f & FLAG_C | FLAG_N | result & FLAG_S | (result === 0 ? FLAG_Z : 0) | (halfCarrySub8(this.regs.a, value, 0) ? FLAG_H : 0) | (bc !== 0 ? FLAG_PV : 0) | result & (FLAG_X | FLAG_Y);
      if (repeat && bc !== 0 && result !== 0) {
        this.enqueueIdle(5, false);
        this.enqueueEffect(() => {
          this.regs.pc = clamp16(this.regs.pc - 2);
        });
      }
    });
  }
  decodeBlockIn(repeat, decrement) {
    this.enqueueIdle(1);
    let value = 0;
    this.enqueueReadIo(() => this.getPair("BC"), (v) => {
      value = v;
    });
    this.enqueueWriteMem(() => this.getPair("HL"), () => value);
    this.enqueueEffect(() => {
      const step = decrement ? -1 : 1;
      this.setPair("HL", clamp16(this.getPair("HL") + step));
      this.regs.b = clamp8(this.regs.b - 1);
      this.regs.f = (this.regs.b === 0 ? FLAG_Z : 0) | FLAG_N;
      if (repeat && this.regs.b !== 0) {
        this.enqueueIdle(5, false);
        this.enqueueEffect(() => {
          this.regs.pc = clamp16(this.regs.pc - 2);
        });
      }
    });
  }
  decodeBlockOut(repeat, decrement) {
    this.enqueueIdle(1);
    let value = 0;
    this.enqueueReadMem(() => this.getPair("HL"), (v) => {
      value = v;
      this.regs.b = clamp8(this.regs.b - 1);
    });
    this.enqueueWriteIo(() => this.getPair("BC"), () => value);
    this.enqueueEffect(() => {
      const step = decrement ? -1 : 1;
      this.setPair("HL", clamp16(this.getPair("HL") + step));
      this.regs.f = (this.regs.b === 0 ? FLAG_Z : 0) | FLAG_N;
      if (repeat && this.regs.b !== 0) {
        this.enqueueIdle(5, false);
        this.enqueueEffect(() => {
          this.regs.pc = clamp16(this.regs.pc - 2);
        });
      }
    });
  }
  getPairByEdOpcode(opcode) {
    const key = opcode >>> 4 & 3;
    if (key === 0) {
      return "BC";
    }
    if (key === 1) {
      return "DE";
    }
    if (key === 2) {
      return "HL";
    }
    return "SP";
  }
  applyDaa(value) {
    const current = value & 255;
    const carryIn = (this.regs.f & FLAG_C) !== 0;
    const halfIn = (this.regs.f & FLAG_H) !== 0;
    const isSub = (this.regs.f & FLAG_N) !== 0;
    let correction = 0;
    let carryOut = carryIn;
    if (!isSub) {
      if (halfIn || (current & 15) > 9) {
        correction |= 6;
      }
      if (carryIn || current > 153) {
        correction |= 96;
        carryOut = true;
      }
    } else {
      if (halfIn) {
        correction |= 6;
      }
      if (carryIn) {
        correction |= 96;
      }
    }
    const result = clamp8(current + (isSub ? -correction : correction));
    this.regs.f = (isSub ? FLAG_N : 0) | result & (FLAG_S | FLAG_X | FLAG_Y) | (result === 0 ? FLAG_Z : 0) | (parity8(result) ? FLAG_PV : 0) | (((current ^ result ^ correction) & 16) !== 0 ? FLAG_H : 0) | (carryOut ? FLAG_C : 0);
    return result;
  }
  getCbAddress(indexMode, displacement) {
    if (indexMode === "HL") {
      return this.getPair("HL");
    }
    return clamp16(this.getPair(indexMode) + displacement);
  }
  addToA(value, carryIn) {
    this.applyAlu8ToA(carryIn ? "ADC" : "ADD", value);
  }
  subFromA(value, carryIn) {
    this.applyAlu8ToA(carryIn ? "SBC" : "SUB", value);
  }
  compareWithA(value) {
    this.applyAlu8ToA("CP", value);
  }
  updateFlagsForIncDec(before, after, isDec) {
    const base = this.regs.f & FLAG_C;
    this.regs.f = base | (isDec ? FLAG_N : 0) | after & (FLAG_X | FLAG_Y) | (after === 0 ? FLAG_Z : 0) | after & FLAG_S | (!isDec && before === 127 ? FLAG_PV : 0) | (isDec && before === 128 ? FLAG_PV : 0) | (!isDec && (before & 15) === 15 ? FLAG_H : 0) | (isDec && (before & 15) === 0 ? FLAG_H : 0);
  }
  rotate8(value, op) {
    const clamped = clamp8(value);
    let result = clamped;
    let carry = 0;
    const carryIn = (this.regs.f & FLAG_C) !== 0 ? 1 : 0;
    switch (op) {
      case "RLC":
        carry = clamped >>> 7 & 1;
        result = clamp8(clamped << 1 | carry);
        break;
      case "RL":
        carry = clamped >>> 7 & 1;
        result = clamp8(clamped << 1 | carryIn);
        break;
      case "RRC":
        carry = clamped & 1;
        result = clamp8(clamped >>> 1 | carry << 7);
        break;
      case "RR":
        carry = clamped & 1;
        result = clamp8(clamped >>> 1 | carryIn << 7);
        break;
      case "SLA":
        carry = clamped >>> 7 & 1;
        result = clamp8(clamped << 1);
        break;
      case "SRA":
        carry = clamped & 1;
        result = clamp8(clamped >>> 1 | clamped & 128);
        break;
      case "SLL":
        carry = clamped >>> 7 & 1;
        result = clamp8(clamped << 1 | 1);
        break;
      case "SRL":
        carry = clamped & 1;
        result = clamp8(clamped >>> 1);
        break;
      default:
        result = clamped;
    }
    this.regs.f = this.getSzxyParityFlags(result) | (carry ? FLAG_C : 0);
    return result;
  }
  applyAlu8ToA(op, value) {
    const left = this.regs.a;
    const right = clamp8(value);
    switch (op) {
      case "ADD":
      case "ADC": {
        const carry = op === "ADC" && (this.regs.f & FLAG_C) !== 0 ? 1 : 0;
        const result = clamp8(left + right + carry);
        this.regs.a = result;
        this.regs.f = result & (FLAG_S | FLAG_X | FLAG_Y) | (result === 0 ? FLAG_Z : 0) | (halfCarryAdd8(left, right, carry) ? FLAG_H : 0) | (overflowAdd8(left, right, result) ? FLAG_PV : 0) | ((left + right + carry & 256) !== 0 ? FLAG_C : 0);
        return;
      }
      case "SUB":
      case "SBC": {
        const carry = op === "SBC" && (this.regs.f & FLAG_C) !== 0 ? 1 : 0;
        const result = clamp8(left - right - carry);
        this.regs.a = result;
        this.regs.f = FLAG_N | result & (FLAG_S | FLAG_X | FLAG_Y) | (result === 0 ? FLAG_Z : 0) | (halfCarrySub8(left, right, carry) ? FLAG_H : 0) | (overflowSub8(left, right, result) ? FLAG_PV : 0) | (left < right + carry ? FLAG_C : 0);
        return;
      }
      case "AND": {
        const result = left & right;
        this.regs.a = result;
        this.regs.f = this.getSzxyParityFlags(result) | FLAG_H;
        return;
      }
      case "XOR": {
        const result = left ^ right;
        this.regs.a = result;
        this.regs.f = this.getSzxyParityFlags(result);
        return;
      }
      case "OR": {
        const result = left | right;
        this.regs.a = result;
        this.regs.f = this.getSzxyParityFlags(result);
        return;
      }
      case "CP": {
        const result = clamp8(left - right);
        this.regs.f = FLAG_N | result & FLAG_S | (result === 0 ? FLAG_Z : 0) | (halfCarrySub8(left, right, 0) ? FLAG_H : 0) | (overflowSub8(left, right, result) ? FLAG_PV : 0) | (left < right ? FLAG_C : 0) | right & (FLAG_X | FLAG_Y);
        return;
      }
      default:
        return;
    }
  }
  getPair(name) {
    switch (name) {
      case "AF":
        return this.regs.a << 8 | this.regs.f;
      case "BC":
        return this.regs.b << 8 | this.regs.c;
      case "DE":
        return this.regs.d << 8 | this.regs.e;
      case "HL":
        return this.regs.h << 8 | this.regs.l;
      case "IX":
        return this.regs.ix;
      case "IY":
        return this.regs.iy;
      case "SP":
        return this.regs.sp;
      default:
        return 0;
    }
  }
  setPair(name, value) {
    const clamped = clamp16(value);
    switch (name) {
      case "AF":
        this.regs.a = clamped >>> 8 & 255;
        this.regs.f = clamped & 255;
        return;
      case "BC":
        this.regs.b = clamped >>> 8 & 255;
        this.regs.c = clamped & 255;
        return;
      case "DE":
        this.regs.d = clamped >>> 8 & 255;
        this.regs.e = clamped & 255;
        return;
      case "HL":
        this.regs.h = clamped >>> 8 & 255;
        this.regs.l = clamped & 255;
        return;
      case "IX":
        this.regs.ix = clamped;
        return;
      case "IY":
        this.regs.iy = clamped;
        return;
      case "SP":
        this.regs.sp = clamped;
        return;
      default:
        return;
    }
  }
  getRegByCode(regCode, indexMode) {
    switch (regCode & 7) {
      case 0:
        return this.regs.b;
      case 1:
        return this.regs.c;
      case 2:
        return this.regs.d;
      case 3:
        return this.regs.e;
      case 4:
        if (indexMode === "IX") {
          return this.regs.ix >>> 8 & 255;
        }
        if (indexMode === "IY") {
          return this.regs.iy >>> 8 & 255;
        }
        return this.regs.h;
      case 5:
        if (indexMode === "IX") {
          return this.regs.ix & 255;
        }
        if (indexMode === "IY") {
          return this.regs.iy & 255;
        }
        return this.regs.l;
      case 7:
        return this.regs.a;
      default:
        return 0;
    }
  }
  setRegByCode(regCode, value, indexMode) {
    const clamped = clamp8(value);
    switch (regCode & 7) {
      case 0:
        this.regs.b = clamped;
        return;
      case 1:
        this.regs.c = clamped;
        return;
      case 2:
        this.regs.d = clamped;
        return;
      case 3:
        this.regs.e = clamped;
        return;
      case 4:
        if (indexMode === "IX") {
          this.regs.ix = (clamped << 8 | this.regs.ix & 255) & 65535;
          return;
        }
        if (indexMode === "IY") {
          this.regs.iy = (clamped << 8 | this.regs.iy & 255) & 65535;
          return;
        }
        this.regs.h = clamped;
        return;
      case 5:
        if (indexMode === "IX") {
          this.regs.ix = (this.regs.ix & 65280 | clamped) & 65535;
          return;
        }
        if (indexMode === "IY") {
          this.regs.iy = (this.regs.iy & 65280 | clamped) & 65535;
          return;
        }
        this.regs.l = clamped;
        return;
      case 7:
        this.regs.a = clamped;
        return;
      default:
        return;
    }
  }
  bumpR() {
    const high = this.regs.r & 128;
    const low = this.regs.r + 1 & 127;
    this.regs.r = high | low;
  }
  getSzxyFlags(value) {
    const clamped = value & 255;
    return clamped & (FLAG_S | FLAG_X | FLAG_Y) | (clamped === 0 ? FLAG_Z : 0);
  }
  getSzxyParityFlags(value) {
    const clamped = value & 255;
    return this.getSzxyFlags(clamped) | (parity8(clamped) ? FLAG_PV : 0);
  }
  handleUnsupported(opcode, prefix) {
    const currentPc = clamp16(this.regs.pc - 1);
    this.options.onUnsupportedOpcode?.(currentPc, opcode, prefix);
    if (this.options.strictUnsupportedOpcodes) {
      throw new Error(`Unsupported opcode ${prefix ? `${prefix} ` : ""}${opcode.toString(16).padStart(2, "0")} at 0x${currentPc.toString(16).padStart(4, "0")}`);
    }
  }
};

// tools/shared/memory-controller.mjs
var MEMORY_VERSION = 1;
var PAGE_BYTES = 4096;
var WINDOW_COUNT = 16;
var SELECTOR_BASE = 128;
var unsigned = (n, maximum, label) => {
  if (!Number.isInteger(n) || n < 0 || n > maximum) throw Error(`Invalid ${label}`);
  return n;
};
function standardMemoryProfile(ramPages = 256) {
  unsigned(ramPages, 32768, "RAM page count");
  if (ramPages < 16) throw Error("Standard profile requires 16 RAM pages");
  return {
    version: MEMORY_VERSION,
    pageBytes: PAGE_BYTES,
    ranges: [{ first: 0, count: ramPages, kind: "ram" }, { first: 32768, count: 64, kind: "rom" }],
    reset: [32768, 32769, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
  };
}
function validateProfile(profile) {
  if (profile?.version !== MEMORY_VERSION || profile.pageBytes !== PAGE_BYTES || !Array.isArray(profile.ranges) || !Array.isArray(profile.reset) || profile.reset.length !== WINDOW_COUNT) {
    throw Error("Invalid memory profile/version");
  }
  const occupied = new Uint8Array(65536);
  for (const r of profile.ranges) {
    unsigned(r.first, 65535, "range start");
    unsigned(r.count, 65536, "range count");
    if (!r.count || r.first + r.count > 65536 || !["ram", "rom"].includes(r.kind)) throw Error("Invalid physical range");
    for (let p = r.first; p < r.first + r.count; p++) {
      if (occupied[p]) throw Error("Overlapping physical ranges");
      occupied[p] = 1;
    }
  }
  profile.reset.forEach((p) => unsigned(p, 65535, "reset selector"));
  return structuredClone(profile);
}
var MemoryController = class _MemoryController {
  #pages = /* @__PURE__ */ new Map();
  #profile;
  #mapping;
  #readWindows;
  #writeWindows;
  constructor(profile = standardMemoryProfile()) {
    this.#profile = validateProfile(profile);
    for (const r of this.#profile.ranges) for (let p = r.first; p < r.first + r.count; p++) {
      this.#pages.set(p, { kind: r.kind, bytes: new Uint8Array(PAGE_BYTES).fill(r.kind === "rom" ? 255 : 0) });
    }
    this.reset();
  }
  get profile() {
    return structuredClone(this.#profile);
  }
  get mapping() {
    return [...this.#mapping];
  }
  reset() {
    this.#mapping = Uint16Array.from(this.#profile.reset);
    this.#readWindows = new Array(WINDOW_COUNT);
    this.#writeWindows = new Array(WINDOW_COUNT);
    for (let w = 0; w < WINDOW_COUNT; w++) this.#resolveWindow(w);
  }
  #resolveWindow(window) {
    const page = this.#pages.get(this.#mapping[window]);
    this.#readWindows[window] = page?.bytes;
    this.#writeWindows[window] = page?.kind === "ram" ? page.bytes : void 0;
  }
  physicalAddress(address) {
    return this.#mapping[address >>> 12] * PAGE_BYTES + (address & 4095);
  }
  locate(address) {
    unsigned(address, 65535, "CPU address");
    return { page: this.#mapping[address >>> 12], offset: address & 4095 };
  }
  read(address) {
    return this.#readWindows[address >>> 12]?.[address & 4095] ?? 255;
  }
  write(address, value) {
    const bytes = this.#writeWindows[address >>> 12];
    if (bytes) bytes[address & 4095] = value;
  }
  ownsPort(address) {
    return (address & 255) >= SELECTOR_BASE && (address & 255) < SELECTOR_BASE + 32;
  }
  input(address) {
    if (!this.ownsPort(address)) return 255;
    const register = (address & 255) - SELECTOR_BASE;
    return this.#mapping[register >>> 1] >>> (register & 1) * 8 & 255;
  }
  output(address, value) {
    if (!this.ownsPort(address)) return false;
    const register = (address & 255) - SELECTOR_BASE, shift = (register & 1) * 8;
    this.#mapping[register >>> 1] = this.#mapping[register >>> 1] & (65535 ^ 255 << shift) | (value & 255) << shift;
    this.#resolveWindow(register >>> 1);
    return true;
  }
  // Host image loading is distinct from a CPU bus write, including for ROM.
  load(page, offset, bytes) {
    unsigned(page, 65535, "physical page");
    unsigned(offset, 4095, "physical offset");
    const target = this.#pages.get(page);
    if (!target || !(bytes instanceof Uint8Array) || offset + bytes.length > PAGE_BYTES) throw Error("Image outside installed page");
    target.bytes.set(bytes, offset);
  }
  peekPhysical(page, offset = 0, length = PAGE_BYTES - offset) {
    unsigned(page, 65535, "physical page");
    unsigned(offset, PAGE_BYTES, "physical offset");
    unsigned(length, PAGE_BYTES - offset, "physical length");
    return this.#pages.get(page)?.bytes.slice(offset, offset + length) ?? new Uint8Array(length).fill(255);
  }
  peekCpu(address = 0, length = 65536 - address) {
    unsigned(address, 65535, "CPU address");
    unsigned(length, 65536 - address, "CPU length");
    return Uint8Array.from({ length }, (_, i) => this.read(address + i));
  }
  snapshot() {
    return {
      version: MEMORY_VERSION,
      profile: this.profile,
      mapping: this.mapping,
      pages: [...this.#pages].map(([id, p]) => ({ id, bytes: p.bytes.slice() }))
    };
  }
  static restore(saved) {
    if (saved?.version !== MEMORY_VERSION || !Array.isArray(saved.mapping) || saved.mapping.length !== WINDOW_COUNT || !Array.isArray(saved.pages)) throw Error("Invalid memory snapshot");
    const memory = new _MemoryController(saved.profile), seen = /* @__PURE__ */ new Set();
    if (saved.pages.length !== memory.#pages.size) throw Error("Incomplete memory snapshot");
    saved.mapping.forEach((p) => unsigned(p, 65535, "snapshot selector"));
    for (const p of saved.pages) {
      if (seen.has(p.id) || !memory.#pages.has(p.id) || !(p.bytes instanceof Uint8Array) || p.bytes.length !== PAGE_BYTES) throw Error("Invalid snapshot page");
      seen.add(p.id);
      memory.load(p.id, 0, p.bytes);
    }
    memory.#mapping = Uint16Array.from(saved.mapping);
    for (let w = 0; w < WINDOW_COUNT; w++) memory.#resolveWindow(w);
    return memory;
  }
};

// tools/shared/byte-input.mjs
var ByteInput = class _ByteInput {
  constructor(bytes = new Uint8Array()) {
    if (!(bytes instanceof Uint8Array)) throw Error("Byte input requires Uint8Array");
    this.bytes = bytes.slice();
    this.position = 0;
  }
  ownsPort(address) {
    return (address & 255) === 224 || (address & 255) === 225;
  }
  input(address) {
    const port = address & 255;
    if (port === 225) return Number(this.position < this.bytes.length);
    if (port !== 224) throw Error("Port does not belong to byte input");
    return this.position < this.bytes.length ? this.bytes[this.position++] : 255;
  }
  reset() {
    this.position = 0;
  }
  snapshot() {
    return { version: 1, bytes: this.bytes.slice(), position: this.position };
  }
  static restore(saved) {
    if (saved?.version !== 1 || !(saved.bytes instanceof Uint8Array) || !Number.isSafeInteger(saved.position) || saved.position < 0 || saved.position > saved.bytes.length) throw Error("Invalid byte input snapshot");
    const input = new _ByteInput(saved.bytes);
    input.position = saved.position;
    return input;
  }
};
function encodeSources(sources) {
  if (!Array.isArray(sources)) throw Error("Expected named byte sources");
  const frames = sources.map((source) => {
    if (typeof source?.name !== "string" || !(source.bytes instanceof Uint8Array)) throw Error("Source requires a name and Uint8Array");
    const kind = source.kind ?? "run";
    if (!["run", "module"].includes(kind)) throw Error("Unknown source kind");
    const name = new TextEncoder().encode(source.name), bytes = source.bytes;
    if (name.length > 4294967295 || bytes.length > 4294967295) throw Error("Source length exceeds u32");
    const frame = new Uint8Array(9 + name.length + bytes.length), view2 = new DataView(frame.buffer);
    frame[0] = Number(kind === "module");
    view2.setUint32(1, name.length, true);
    view2.setUint32(5, bytes.length, true);
    frame.set(name, 9);
    frame.set(bytes, 9 + name.length);
    return frame;
  });
  const result = new Uint8Array(frames.reduce((n, frame) => n + frame.length, 0));
  let at = 0;
  for (const frame of frames) {
    result.set(frame, at);
    at += frame.length;
  }
  return result;
}

// tools/shared/storage-device.mjs
var StorageDevice = class _StorageDevice {
  constructor(bytes = new Uint8Array(), { readOnly = false } = {}) {
    if (!(bytes instanceof Uint8Array) || bytes.length > 4294967295 || typeof readOnly !== "boolean") throw Error("Invalid storage medium");
    this.bytes = new Uint8Array(bytes);
    this.readOnly = readOnly;
    this.reset();
  }
  reset() {
    this.address = 0;
    this.error = 0;
  }
  ownsPort(address) {
    const p = address & 255;
    return p >= 160 && p <= 171;
  }
  input(address) {
    const p = address & 255;
    if (p >= 160 && p <= 163) return Math.floor(this.address / 2 ** ((p - 160) * 8)) & 255;
    if (p === 164) {
      if (this.address >= this.bytes.length) {
        this.error = 1;
        return 255;
      }
      return this.bytes[this.address++];
    }
    if (p === 165) return 1 | Number(this.readOnly) * 2 | Number(this.address < this.bytes.length) * 4 | Number(this.error !== 0) * 128;
    if (p === 166) return this.error;
    if (p === 167) return 1;
    if (p >= 168 && p <= 171) return Math.floor(this.bytes.length / 2 ** ((p - 168) * 8)) & 255;
    return 255;
  }
  output(address, value) {
    const p = address & 255;
    value &= 255;
    if (!this.ownsPort(address)) return false;
    if (p >= 160 && p <= 163) {
      const weight = 2 ** ((p - 160) * 8), old = Math.floor(this.address / weight) & 255;
      this.address += (value - old) * weight;
    } else if (p === 164) {
      if (this.address >= this.bytes.length) this.error = 1;
      else if (this.readOnly) this.error = 2;
      else this.bytes[this.address++] = value;
    } else if (p === 166 && value === 0) this.error = 0;
    return true;
  }
  snapshot() {
    return { version: 1, bytes: this.bytes.slice(), readOnly: this.readOnly, address: this.address, error: this.error };
  }
  static restore(saved) {
    if (saved?.version !== 1 || typeof saved.readOnly !== "boolean" || !Number.isInteger(saved.address) || saved.address < 0 || saved.address > 4294967295 || ![0, 1, 2].includes(saved.error)) throw Error("Invalid storage snapshot");
    const d = new _StorageDevice(saved.bytes, { readOnly: saved.readOnly });
    d.address = saved.address;
    d.error = saved.error;
    return d;
  }
};

// tools/shared/standard-input.mjs
var StandardInput = class _StandardInput {
  constructor(bytes = new Uint8Array(), { closed = true } = {}) {
    if (!(bytes instanceof Uint8Array) || typeof closed !== "boolean") throw Error("Invalid standard input");
    this.bytes = new Uint8Array(bytes);
    this.closed = closed;
    this.position = 0;
  }
  ownsPort(address) {
    const p = address & 255;
    return p === 226 || p === 227;
  }
  input(address) {
    const available = this.position < this.bytes.length, p = address & 255;
    if (p === 227) return Number(available) | Number(this.closed && !available) * 2;
    if (p === 226) return available ? this.bytes[this.position++] : 255;
    return 255;
  }
  reset() {
    this.position = 0;
  }
  snapshot() {
    return { version: 1, bytes: this.bytes.slice(), position: this.position, closed: this.closed };
  }
  static restore(saved) {
    if (saved?.version !== 1 || typeof saved.closed !== "boolean" || !(saved.bytes instanceof Uint8Array) || !Number.isSafeInteger(saved.position) || saved.position < 0 || saved.position > saved.bytes.length) throw Error("Invalid standard input snapshot");
    const input = new _StandardInput(saved.bytes, { closed: saved.closed });
    input.position = saved.position;
    return input;
  }
};

// tools/shared/clock-device.mjs
var ClockDevice = class _ClockDevice {
  constructor({ now = Date.now } = {}) {
    if (typeof now !== "function") throw Error("Invalid clock source");
    this.now = now;
    this.reset();
  }
  ownsPort(address) {
    const p = address & 255;
    return p === 176 || p === 177;
  }
  reset() {
    this.bytes = Array(8).fill(0);
    this.cursor = 8;
  }
  output(address, value) {
    if (!this.ownsPort(address)) return false;
    if ((address & 255) === 176 && value === 1) {
      const ms = this.now();
      if (!Number.isSafeInteger(ms)) throw Error("Invalid wall-clock milliseconds");
      let n = BigInt.asUintN(64, BigInt(ms));
      this.bytes = Array.from({ length: 8 }, () => {
        const b = Number(n & 255n);
        n >>= 8n;
        return b;
      });
      this.cursor = 0;
    }
    return true;
  }
  input(address) {
    if ((address & 255) === 176) return 1;
    if ((address & 255) !== 177 || this.cursor === 8) return 255;
    return this.bytes[this.cursor++];
  }
  snapshot() {
    return { version: 1, bytes: [...this.bytes], cursor: this.cursor };
  }
  static restore(saved, options) {
    if (saved?.version !== 1 || !Array.isArray(saved.bytes) || saved.bytes.length !== 8 || !saved.bytes.every((n) => Number.isInteger(n) && n >= 0 && n <= 255) || !Number.isInteger(saved.cursor) || saved.cursor < 0 || saved.cursor > 8) throw Error("Invalid clock snapshot");
    const d = new _ClockDevice(options);
    d.bytes = [...saved.bytes];
    d.cursor = saved.cursor;
    return d;
  }
};

// tools/shared/perl-computer.mjs
var stackOpcode = new Uint8Array(256);
for (const byte of [
  49,
  51,
  59,
  249,
  123,
  237,
  221,
  253,
  203,
  201,
  205,
  69,
  77,
  85,
  93,
  101,
  109,
  117,
  125
]) {
  stackOpcode[byte] = 1;
}
for (let byte = 0; byte < 256; byte++) {
  if ([192, 196, 199].includes(byte & 199) || [193, 197].includes(byte & 207)) {
    stackOpcode[byte] = 1;
  }
}
var PerlComputer = class _PerlComputer {
  constructor({
    memory = new MemoryController(standardMemoryProfile()),
    entry = 0,
    maxTstates = 2e7,
    traceLimit = 4096,
    readIo = null,
    observeBus = null,
    observePhase = null,
    input = new ByteInput(),
    storage = new StorageDevice(),
    stdin = new StandardInput(),
    clock = new ClockDevice()
  } = {}) {
    if (!(memory instanceof MemoryController) || !(input instanceof ByteInput) || !(storage instanceof StorageDevice) || !(stdin instanceof StandardInput) || !(clock instanceof ClockDevice) || !Number.isInteger(entry) || entry < 0 || entry > 65535 || !Number.isSafeInteger(maxTstates) || maxTstates < 1 || !Number.isSafeInteger(traceLimit) || traceLimit < 0) throw Error("Invalid machine configuration");
    this.memory = memory;
    this.input = input;
    this.storage = storage;
    this.stdin = stdin;
    this.clock = clock;
    const owners = [memory, input, storage, stdin, clock];
    for (let p = 0; p < 256; p++) if (owners.filter((d) => d.ownsPort(p)).length > 1 || p >= 240 && owners.some((d) => d.ownsPort(p))) throw Error("Overlapping device ports");
    this.options = { maxTstates, traceLimit, readIo, observeBus, observePhase };
    this.cpu = new Z80Cpu({ strictUnsupportedOpcodes: true });
    const initial = this.cpu.getState();
    initial.registers.pc = entry;
    this.cpu.loadState(initial);
    this.clearObservation();
  }
  clearObservation() {
    this.pins = this.cpu.getPinsOut();
    this.previousWrite = false;
    this.readLatch = null;
    this.stdout = [];
    this.stderr = [];
    this.io = [];
    this.trace = [];
    this.phases = [];
    this.writes = /* @__PURE__ */ new Map();
    this.traceLow = 0;
    this.traceUpper = 0;
    this.traceTop = 0;
    this.traceCount = 0;
    this.phase = 0;
    this.exitCode = null;
    this.termination = null;
    this.fault = null;
    this.minSp = 65536;
    this.memoryWrites = 0;
    this.bankWrites = 0;
    this.ioReads = 0;
  }
  get done() {
    return this.termination !== null;
  }
  reset() {
    this.cpu.reset();
    this.memory.reset();
    this.input.reset();
    this.storage.reset();
    this.stdin.reset();
    this.clock.reset();
    this.clearObservation();
  }
  observe() {
    const p = this.pins;
    const writing = !!(p.wr && (p.mreq || p.iorq) && p.dataOut !== null);
    if (writing && !this.previousWrite) {
      const address = p.addr & 65535, value = p.dataOut & 255;
      if (p.mreq) {
        const key = this.memory.physicalAddress(address);
        this.memory.write(address, value);
        this.memoryWrites++;
        this.writes.set(key, (this.writes.get(key) ?? 0) + 1);
        if (this.options.observeBus) {
          const { registers, tstates } = this.cpu.getState();
          this.options.observeBus({ kind: "memory-write", address, value, page: Math.floor(key / 4096), offset: key & 4095, pc: registers.pc, tstates });
        }
      } else {
        const port = address & 255;
        if (this.memory.output(address, value)) this.bankWrites++;
        else if (this.storage.output(address, value)) {
        } else if (this.clock.output(address, value)) {
        } else if (port === 240) this.stdout.push(value);
        else if (port === 241) this.stderr.push(value);
        else if (port === 242) {
          if (this.exitCode !== null) throw Error("Duplicate exit notification");
          this.exitCode = value;
        } else if (port === 243) this.traceLow = value;
        else if (port === 244) {
          this.traceCount++;
          if (this.trace.length < this.options.traceLimit) {
            const { registers, tstates } = this.cpu.getState();
            this.trace.push({ id: this.traceLow + value * 256 + this.traceUpper * 65536 + this.traceTop * 16777216, tstates, pc: registers.pc, cpuSp: registers.sp });
          }
        } else if (port === 245) {
          this.phase = value;
          const event = { phase: value, tstates: this.cpu.getState().tstates };
          this.phases.push(event);
          this.options.observePhase?.(event);
        } else if (port === 248) this.traceUpper = value;
        else if (port === 249) this.traceTop = value;
        if (this.io.length < this.options.traceLimit || this.options.observeBus) {
          const { registers, tstates } = this.cpu.getState();
          const event = { kind: "io-write", address, port, value, pc: registers.pc, tstates, mapping: this.memory.mapping };
          if (this.io.length < this.options.traceLimit) this.io.push(event);
          this.options.observeBus?.(event);
        }
      }
    }
    this.previousWrite = writing;
    if (p.mreq && p.rd && this.options.observeBus) this.options.observeBus({ kind: "memory-read", address: p.addr, ...this.memory.locate(p.addr), tstates: this.cpu.getState().tstates });
    const reading = p.iorq && p.rd;
    if (!reading) this.readLatch = null;
    else if (this.readLatch === null) {
      this.readLatch = this.memory.ownsPort(p.addr) ? this.memory.input(p.addr) : this.input.ownsPort(p.addr) ? this.input.input(p.addr) : this.storage.ownsPort(p.addr) ? this.storage.input(p.addr) : this.stdin.ownsPort(p.addr) ? this.stdin.input(p.addr) : this.clock.ownsPort(p.addr) ? this.clock.input(p.addr) : (this.options.readIo?.(p.addr) ?? 255) & 255;
      this.ioReads++;
    }
  }
  // Ordinary execution samples registers at observable bus transitions and
  // slice endpoints. Bus pins and consuming device reads still run every tick.
  // Debugger predicates and external callbacks use the exact per-tick path.
  advance(budget = 25e3, until, untilEvent) {
    if (!Number.isSafeInteger(budget) || budget < 1) throw Error("Invalid execution slice");
    let traceCount = this.traceCount, phaseCount = this.phases.length, outputLength = this.stdout.length;
    const eventReached = untilEvent ? () => {
      if (this.traceCount === traceCount && this.phases.length === phaseCount && this.stdout.length === outputLength) return false;
      traceCount = this.traceCount;
      phaseCount = this.phases.length;
      outputLength = this.stdout.length;
      return untilEvent(this);
    } : null;
    if (until || this.options.observeBus || this.options.readIo || this.instructionObserver) return this.advanceObserved(
      budget,
      eventReached ? (m) => until?.(m) || eventReached() : until
    );
    let ticks = 0, tstates = this.cpu.getState().tstates;
    let previousBus = -2, previousM1 = false, haltCandidate = false, stackActive = true;
    const input = { data: 255, wait: false, int: false, nmi: false, busrq: false, reset: false };
    let pins = this.pins;
    const cpu = this.cpu, mem = this.memory, limit2 = this.options.maxTstates;
    try {
      while (!this.done) {
        const p = pins;
        if (p.iorq) {
          this.pins = p;
          this.observe();
        } else {
          this.readLatch = null;
          if (p.wr && p.mreq && p.dataOut !== null) {
            if (!this.previousWrite) {
              const key = mem.physicalAddress(p.addr);
              mem.write(p.addr, p.dataOut);
              this.memoryWrites++;
              this.writes.set(key, (this.writes.get(key) ?? 0) + 1);
            }
            this.previousWrite = true;
          } else {
            this.previousWrite = false;
          }
        }
        const bus = p.mreq ? p.addr & 65535 | (p.rd ? 65536 : 0) | (p.wr ? 131072 : 0) : -1;
        if (!ticks || stackActive && (p.m1 && !previousM1 || bus !== -1 && bus !== previousBus) || haltCandidate || p.halt || ticks >= budget || tstates >= limit2) {
          const state = cpu.getState();
          tstates = state.tstates;
          if (state.registers.sp >= 61440) this.minSp = Math.min(this.minSp, state.registers.sp);
          if (state.halted && state.queueDepth === 0) {
            this.termination = this.exitCode === null ? "halt-without-exit" : this.exitCode ? "abnormal" : "normal";
            break;
          }
          if (!state.queueDepth) haltCandidate = false;
        }
        previousBus = bus;
        previousM1 = p.m1;
        if (tstates >= limit2) {
          this.termination = "timeout";
          break;
        }
        if (eventReached?.()) break;
        if (ticks >= budget) break;
        input.data = p.rd ? p.mreq ? mem.read(p.addr) : p.iorq ? this.readLatch ?? 255 : 255 : 255;
        if (p.m1 && p.mreq && p.rd) {
          stackActive = stackOpcode[input.data];
          if (input.data === 118) haltCandidate = true;
        }
        pins = cpu.tick(input);
        tstates++;
        ticks++;
      }
    } catch (error) {
      this.fault = String(error.message ?? error);
      this.termination = "machine-fault";
    }
    this.pins = pins;
    return ticks;
  }
  advanceObserved(budget = 25e3, until) {
    if (!Number.isSafeInteger(budget) || budget < 1) throw Error("Invalid execution slice");
    let ticks = 0;
    try {
      while (!this.done) {
        this.observe();
        const state = this.cpu.getState();
        if (ticks && !state.queueDepth) this.instructionObserver?.complete(state);
        if (state.registers.sp >= 61440) this.minSp = Math.min(this.minSp, state.registers.sp);
        if (state.halted && state.queueDepth === 0) {
          this.termination = this.exitCode === null ? "halt-without-exit" : this.exitCode ? "abnormal" : "normal";
          break;
        }
        if (state.tstates >= this.options.maxTstates) {
          this.termination = "timeout";
          break;
        }
        if (ticks >= budget || until?.(this)) break;
        const p = this.pins;
        const data = p.rd ? p.mreq ? this.memory.read(p.addr) : p.iorq ? this.readLatch ?? 255 : 255 : 255;
        this.instructionObserver?.bus(p, data);
        this.pins = this.cpu.tick({ data, wait: false, int: false, nmi: false, busrq: false, reset: false });
        ticks++;
      }
    } catch (error) {
      this.fault = String(error.message ?? error);
      this.termination = "machine-fault";
    }
    return ticks;
  }
  run() {
    while (!this.done) this.advance();
    return this;
  }
  stop() {
    if (!this.done) this.termination = "stopped";
  }
  snapshot() {
    this.observe();
    const cpu = this.cpu.getState();
    if (this.options.readIo || cpu.queueDepth || cpu.iff1 || cpu.iff2 || cpu.pendingNmi || cpu.pendingInt || cpu.halted || this.done) throw Error("Snapshot requires an inactive-interrupt instruction boundary and built-in devices");
    return {
      version: 5,
      cpu,
      memory: this.memory.snapshot(),
      input: this.input.snapshot(),
      storage: this.storage.snapshot(),
      stdin: this.stdin.snapshot(),
      clock: this.clock.snapshot(),
      options: { maxTstates: this.options.maxTstates, traceLimit: this.options.traceLimit },
      observation: Object.fromEntries(["stdout", "stderr", "io", "trace", "phases", "writes", "traceLow", "traceUpper", "traceTop", "traceCount", "phase", "exitCode", "minSp", "memoryWrites", "bankWrites", "ioReads"].map((k) => [k, structuredClone(this[k])]))
    };
  }
  static restore(saved, { clockNow } = {}) {
    if (saved?.version !== 5 || saved.cpu?.queueDepth || saved.cpu?.iff1 || saved.cpu?.iff2 || saved.cpu?.pendingNmi || saved.cpu?.pendingInt || saved.cpu?.halted) throw Error("Invalid machine snapshot boundary");
    const machine = new _PerlComputer({ ...saved.options, memory: MemoryController.restore(saved.memory), input: ByteInput.restore(saved.input), storage: StorageDevice.restore(saved.storage), stdin: StandardInput.restore(saved.stdin), clock: ClockDevice.restore(saved.clock, clockNow ? { now: clockNow } : void 0) });
    machine.cpu.loadState(saved.cpu);
    machine.pins = machine.cpu.getPinsOut();
    for (const k of ["stdout", "stderr", "io", "trace", "phases", "writes", "traceLow", "traceUpper", "traceTop", "traceCount", "phase", "exitCode", "minSp", "memoryWrites", "bankWrites", "ioReads"]) machine[k] = structuredClone(saved.observation[k]);
    return machine;
  }
  result() {
    return {
      state: this.cpu.getState(),
      stdout: Uint8Array.from(this.stdout),
      stderr: Uint8Array.from(this.stderr),
      exitCode: this.exitCode,
      termination: this.termination,
      fault: this.fault,
      io: this.io,
      trace: this.trace,
      traceCount: this.traceCount,
      phases: this.phases,
      minSp: this.minSp,
      mapping: this.memory.mapping,
      memoryWrites: this.memoryWrites,
      bankWrites: this.bankWrites,
      ioReads: this.ioReads
    };
  }
};

// tools/shared/bank-image.mjs
var BANK_IMAGE_VERSION = 1;
var CURRENT_BANK_ABI = 69;
function loadBankImage(image, { ramPages = 256 } = {}) {
  if (image?.version !== BANK_IMAGE_VERSION || !Number.isInteger(image.abi) || image.abi < 24 || image.abi > CURRENT_BANK_ABI || image.entry !== 0 || !Array.isArray(image.pages) || !Array.isArray(image.placements)) throw Error("Unsupported bank image/version/ABI");
  const romPages = image.abi >= 45 ? image.romPages : 64;
  if (!Number.isInteger(romPages) || romPages < 2 || romPages > 32768) throw Error("Invalid installed ROM size");
  const profile = standardMemoryProfile(ramPages), seen = /* @__PURE__ */ new Set(), covered = /* @__PURE__ */ new Set();
  profile.ranges = profile.ranges.map((r) => r.kind === "rom" ? { ...r, count: romPages } : r);
  for (const p of image.placements) {
    const data2 = p.kind === "data", count = data2 ? p.pageCount : 2;
    if (p.kind !== void 0 && p.kind !== "data" || !Number.isInteger(p.firstPage) || p.firstPage < 32768 || !Number.isInteger(count) || count < 1 || p.firstPage + count > 32768 + romPages || !Number.isInteger(p.bytes) || p.bytes < 1 || p.bytes > count * 4096 || data2 && (p.origin !== 16384 && !(image.abi >= 60 && p.origin === 53248) || Math.ceil(p.bytes / 4096) !== count) || !data2 && p.origin !== (p.firstPage === 32768 ? 0 : 8192)) throw Error("Invalid bank section placement");
    for (let id = p.firstPage; id < p.firstPage + count; id++) {
      if (covered.has(id)) throw Error("Overlapping physical placement");
      covered.add(id);
    }
  }
  for (const p of image.pages) {
    if (!covered.has(p.id) || seen.has(p.id) || !Array.isArray(p.bytes) || p.bytes.length !== 4096 || p.bytes.some((b) => !Number.isInteger(b) || b < 0 || b > 255)) throw Error("Invalid or duplicate image page");
    seen.add(p.id);
  }
  if (seen.size !== covered.size || !seen.has(32768) || !seen.has(32769)) throw Error("Incomplete bank image");
  const boot = image.bootProfile;
  if (!boot || boot.bytes !== 16 || !Number.isInteger(boot.offset) || boot.offset < 0 || boot.offset > 4080 || ![32768, 32769].includes(boot.page) || boot.cpuAddress !== (boot.page - 32768) * 4096 + boot.offset) throw Error("Invalid boot profile location");
  const data = image.pages.find((p) => p.id === boot.page).bytes, words2 = Array.from({ length: 8 }, (_, i) => data[boot.offset + i * 2] | data[boot.offset + i * 2 + 1] << 8);
  if (words2.some((v, i) => v !== [19778, 1, 4096, 0, 256, 32768, romPages, 16][i])) throw Error("Invalid boot profile contents");
  const memory = new MemoryController(profile);
  for (const p of image.pages) memory.load(p.id, 0, Uint8Array.from(p.bytes));
  memory.load(boot.page, boot.offset + 8, Uint8Array.of(ramPages & 255, ramPages >>> 8));
  return memory;
}

// tools/shared/bank-directory.mjs
var u16 = (b, p = 0) => b[p] | b[p + 1] << 8;
var u32 = (b, p = 0) => new DataView(b.buffer, b.byteOffset, b.byteLength).getUint32(p, true);
var directoryPointer = (b, p = 0) => ({ page: u16(b, p), offset: u16(b, p + 2) });
function readDirectoryHeader(read, root) {
  if (root.page === 65535) return null;
  if (root.offset < 64 || root.offset > 4080 || root.offset % 16) throw Error("Invalid directory header position");
  const b = read(root.page, root.offset, 16), depth = b[8];
  if (depth > 4) throw Error("Invalid directory depth");
  const span = 2 ** ((4 - depth) * 8), prefix = Math.floor(u32(b, 4) / span) * span;
  return { root, child: directoryPointer(b), depth, prefix };
}
function lookupDirectory(read, root, key) {
  const h = readDirectoryHeader(read, root);
  if (!h || Math.floor(key / 2 ** ((4 - h.depth) * 8)) * 2 ** ((4 - h.depth) * 8) !== h.prefix) throw Error(`Missing directory entry ${key}`);
  let p = h.child;
  for (let depth = h.depth; depth < 4; depth++) {
    if (p.page === 65535) throw Error(`Missing directory entry ${key}`);
    if (p.offset < 64 || p.offset > 3072 || p.offset % 1024 !== 64) throw Error("Invalid directory table position");
    const index = Math.floor(key / 2 ** ((3 - depth) * 8)) % 256;
    p = directoryPointer(read(p.page, p.offset + index * 4, 4));
  }
  if (p.page === 65535) throw Error(`Missing directory entry ${key}`);
  return p;
}

// tools/shared/bank-observation.mjs
var u162 = (b, p = 0) => b[p] + b[p + 1] * 256;
var u322 = (b, p = 0) => new DataView(b.buffer, b.byteOffset, b.byteLength).getUint32(p, true);
var pointer = (b, p = 0) => ({ page: u162(b, p), offset: u162(b, p + 2) });
var sizes = { U32: 128, FN32: 64, T32: 64 };
var spaces = ["U32", "O32", "V32", "VC", "BF", "B32", "FN32", "T32", "X32", "CC32"];
var text = (b) => new TextDecoder().decode(b);
function numericValue(bytes) {
  const tag = bytes[0];
  if (tag < 15 || tag > 17) return null;
  const data = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const hex2 = Array.from(bytes.slice(8, 16), (n) => n.toString(16).padStart(2, "0")).join("");
  const number = tag === 17 ? data.getFloat64(8, true) : null;
  const text2 = tag === 15 ? data.getBigInt64(8, true).toString() : tag === 16 ? data.getBigUint64(8, true).toString() : Object.is(number, -0) ? "-0" : String(number);
  return { kind: ["IV64", "UV64", "NV"][tag - 15], text: text2, hex: hex2 };
}
function createDisplayReader(memory, symbols, { maxBytes = 262144, maxSteps = 8192, maxRows = 256 } = {}) {
  for (const n of [maxBytes, maxSteps, maxRows]) if (!Number.isSafeInteger(n) || n < 1) throw Error("Invalid observation budget");
  let bytesRead = 0, steps = 0;
  const issues = /* @__PURE__ */ new Set(), cache = /* @__PURE__ */ new Map();
  const ram = memory.profile.ranges.find((r) => r.kind === "ram" && r.first === 0)?.count ?? 0;
  function read(page, offset, length) {
    if (steps >= maxSteps || bytesRead + length > maxBytes) throw Error("Observation budget reached");
    steps++;
    if (!Number.isInteger(page) || page < 17 || page >= ram || offset < 0 || offset + length > 4096) throw Error("Unpublished or invalid physical position");
    bytesRead += length;
    return memory.peekPhysical(page, offset, length);
  }
  const resident = (address, length) => memory.peekPhysical(14, address & 4095, length);
  function attempt(fn, fallback = null) {
    try {
      return fn();
    } catch (e) {
      issues.add(e.message);
      return fallback;
    }
  }
  function record(space, id) {
    return attempt(() => {
      if (!spaces.includes(space) || !Number.isInteger(id) || id < 1 || id > 4294967295) throw Error("Unpublished or invalid managed ID");
      const key = space + ":" + id;
      if (cache.has(key)) return cache.get(key);
      let p;
      try {
        p = lookupDirectory(read, pointer(resident(symbols[space + "_NAMESPACE"], 4)), id);
      } catch (e) {
        if (e.message.startsWith("Missing directory entry")) throw Error("Managed ID is not published");
        throw e;
      }
      const r = { id, ...p, bytes: read(p.page, p.offset, sizes[space] ?? 32) };
      cache.set(key, r);
      return r;
    });
  }
  function scan(space) {
    const rows = [], seen = /* @__PURE__ */ new Set();
    let complete = true;
    attempt(() => {
      function walk(p, depth, key) {
        if (p.page === 65535) return;
        if (depth === 4) {
          if (rows.length >= maxRows) throw Error("Record display limit reached");
          const r = { id: key, ...p, bytes: read(p.page, p.offset, sizes[space] ?? 32) };
          rows.push(r);
          cache.set(space + ":" + key, r);
          return;
        }
        const identity = p.page * 4096 + p.offset;
        if (seen.has(identity)) throw Error("Partial directory: repeated node");
        seen.add(identity);
        const b = read(p.page, p.offset, 1024);
        for (let i = 0; i < 256; i++) {
          const next = pointer(b, i * 4);
          if (next.page === 65535) continue;
          const id = key + i * 2 ** ((3 - depth) * 8);
          if (depth < 3) walk(next, depth + 1, id);
          else {
            if (rows.length >= maxRows) throw Error("Record display limit reached");
            const r = { id, ...next, bytes: read(next.page, next.offset, sizes[space] ?? 32) };
            rows.push(r);
            cache.set(space + ":" + id, r);
          }
        }
      }
      const header = readDirectoryHeader(read, pointer(resident(symbols[space + "_NAMESPACE"], 4)));
      if (header) walk(header.child, header.depth, header.prefix);
    }, false) === false && (complete = false);
    return { rows, complete };
  }
  function buffer(id, start = 0, count = 160) {
    return attempt(() => {
      const r = record("BF", id);
      if (!r) throw Error("Buffer descriptor unavailable");
      const b = r.bytes, length = u322(b, 4), capacity = u322(b, 8), root = pointer(b, 12);
      if (length > capacity || !Number.isSafeInteger(start) || start < 0 || start > length || !Number.isSafeInteger(count) || count < 0 || count > maxBytes) throw Error("Partial buffer descriptor or invalid display range");
      const n = Math.min(count, length - start), out = new Uint8Array(n);
      for (let at = 0; at < n; ) {
        let p = root;
        const pos = start + at;
        if (!(b[20] & 1)) p = lookupDirectory(read, root, Math.floor(pos / 4096));
        const offset = p.offset + (b[20] & 1 ? pos : pos % 4096), chunk = Math.min(n - at, 4096 - offset);
        if (chunk < 1) throw Error("Partial buffer page");
        out.set(read(p.page, offset, chunk), at);
        at += chunk;
      }
      return { id, length, capacity, bytes: out, truncated: start + n < length };
    });
  }
  function vector(id, firstSlot = 0) {
    if (!id) return { id: 0, length: 0, capacity: 0, width: 0, rows: [], truncated: false };
    return attempt(() => {
      const r = record("VC", id);
      if (!r) throw Error("Vector unavailable");
      const b = r.bytes, length = u322(b), capacity = u322(b, 4), width = u162(b, 12), bufferId = u322(b, 8);
      if (![1, 2, 4, 8, 16, 32, 64].includes(width) || length > capacity) throw Error("Partial vector descriptor");
      const n = Math.min(length, maxRows), start = Math.min(firstSlot, length - n);
      const data = n ? buffer(bufferId, start * width, n * width) : { bytes: new Uint8Array() };
      if (!data || data.bytes.length !== n * width) throw Error("Partial vector buffer");
      return { id, length, capacity, width, bufferId, rows: Array.from({ length: n }, (_, i) => [...data.bytes.slice(i * width, (i + 1) * width)]), truncated: n < length };
    });
  }
  return {
    record,
    scan,
    buffer,
    vector,
    resident,
    read,
    attempt,
    issues,
    stats: () => ({ bytesRead, steps, maxBytes, maxSteps, maxRows })
  };
}
var codeIndexes = /* @__PURE__ */ new WeakMap();
function codeIndex(table) {
  if (!table) return [];
  let entries = Object.isFrozen(table) ? codeIndexes.get(table) : null;
  if (!entries) {
    entries = Object.entries(table).sort((a, b) => a[1] - b[1]);
    if (Object.isFrozen(table)) codeIndexes.set(table, entries);
  }
  return entries;
}
function locateCode(image, memory, address) {
  const physical = memory.locate(address);
  const section = image.placements.find((s) => physical.page >= s.firstPage && physical.page < s.firstPage + (s.pageCount ?? 2));
  if (!section) return { address, ...physical, symbol: null };
  const local = section.origin + (physical.page - section.firstPage) * 4096 + physical.offset;
  const kernel = image.kernel.sections.find((s) => s.firstPage === section.firstPage);
  const residentKernel = section.section === "resident" && kernel && local >= kernel.codeOrigin;
  const table = section.section === "resident" && !residentKernel ? image.symbols : kernel?.codeSymbols;
  const entries = codeIndex(table), end = Math.min(local, section.origin + section.bytes - 1);
  let low = 0, high = entries.length;
  while (low < high) {
    const middle = low + high >>> 1;
    if (entries[middle][1] <= end) low = middle + 1;
    else high = middle;
  }
  const match = low && entries[low - 1][1] >= section.origin ? entries[low - 1] : null;
  return { address, ...physical, section: section.section, symbol: match?.[0] ?? null, displacement: match ? local - match[1] : null };
}
function observeBank(machine, image, { unitId = null, followOp = false, raw = null, activeOnly = false, treeOnly = false, ...limits } = {}) {
  const s = image.kernel.symbols, memory = machine.memory, state = machine.cpu.getState();
  const view2 = createDisplayReader(memory, s, limits), { record, buffer, vector, resident, attempt } = view2;
  const root = (name) => u322(resident(s[name], 4));
  const initialized = machine.phases.length > 0;
  const roots = initialized ? Object.fromEntries(["M32_UNIT", "M32_COMPILER", "M32_EXECUTION", "M32_GLOBAL", "M32_STASH", "M32_FRAMES"].map((n) => [n, root(n)])) : {};
  function context(space, id) {
    if (!id) return null;
    const r = record(space, id);
    return r ? attempt(() => ({ id, page: u162(r.bytes), bytes: view2.read(u162(r.bytes), 0, 4096) })) : null;
  }
  const x = initialized ? context("X32", roots.M32_EXECUTION) : null;
  function readOp2(id, unit) {
    const r = record("O32", id);
    if (!r) return null;
    const b = r.bytes, loc = u322(b, 20) ? record("T32", u322(b, 20)) : null;
    return { id: r.id, page: r.page, offset: r.offset, kind: u162(b), flags: u162(b, 2), next: u322(b, 4), child: u322(b, 8), sibling: u322(b, 12), operand: u322(b, 16), location: u322(b, 20), aux: u322(b, 24), ownerSlot: u322(b, 28), unit, line: loc ? u322(loc.bytes, 4) : null, sourceOffset: loc ? u322(loc.bytes, 8) : null, lineDirected: !!(loc && s.CC59_LINE_ACTIVE !== void 0 && loc.bytes[40]) };
  }
  const parsing = machine.phase === 1 || machine.phase === 2;
  const activeOp = !parsing && x && u322(x.bytes, 8) ? readOp2(u322(x.bytes, 8), u322(x.bytes)) : null;
  const following = followOp && unitId == null;
  const focus = following ? activeOp : null;
  const selectedId = unitId ?? activeOp?.unit ?? roots.M32_UNIT;
  if (activeOnly) {
    const unit = selectedId && record("U32", selectedId);
    const name = unit && buffer(u322(unit.bytes, 28));
    const c = parsing && context("CC32", roots.M32_COMPILER);
    const compiler2 = c ? { position: u322(c.bytes, 20), line: u322(c.bytes, 24), length: u322(c.bytes, 32), state: u162(c.bytes, 50) } : null;
    return {
      activeOp,
      compiler: compiler2,
      selectedUnit: name ? { id: selectedId, name: text(name.bytes) } : null,
      pc: locateCode(image, memory, state.registers.pc)
    };
  }
  const sourceUnitId = parsing ? roots.M32_UNIT : activeOp?.unit;
  const generatedSource = !treeOnly && sourceUnitId ? attempt(() => {
    const unit = record("U32", sourceUnitId);
    if (!unit || !(unit.bytes[40] & 6)) return null;
    const name = buffer(u322(unit.bytes, 28)), data = buffer(u322(unit.bytes, 24), 0, 65536);
    return name && data ? { unit: sourceUnitId, origin: unit.bytes[40] & 4 ? "file" : "eval", name: text(name.bytes), text: text(data.bytes), length: data.length, truncated: data.truncated } : null;
  }) : null;
  const selectedRecord = initialized && selectedId ? record("U32", selectedId) : null;
  const ops = [];
  let latestCompiledOp = null;
  if (selectedRecord) {
    const tail = following && parsing;
    const maxRows = view2.stats().maxRows;
    const vectorId = u322(selectedRecord.bytes, 4);
    let start = 0;
    if (tail) start = Infinity;
    else if (focus) start = Math.max(0, focus.ownerSlot - Math.floor(maxRows / 2));
    while (true) {
      const owned = vector(vectorId, start);
      if (!owned) break;
      const rows = owned.rows, first = Math.min(start, owned.length - rows.length);
      if (owned.truncated) view2.issues.add("OP display limit reached");
      for (let i = 0; i < rows.length; i++) {
        const index = tail ? rows.length - 1 - i : i;
        const id = u322(Uint8Array.from(rows[index]));
        if (!id) continue;
        const op = readOp2(id, selectedId);
        if (!op) continue;
        if (tail && (!op.kind || op.ownerSlot !== first + index)) continue;
        if (tail && !latestCompiledOp) latestCompiledOp = op;
        ops.push(op);
      }
      if (!tail || latestCompiledOp || !first) break;
      start = Math.max(0, first - maxRows);
    }
    if (tail) ops.reverse();
  }
  if (focus && !ops.some((o) => o.id === focus.id)) {
    if (ops.length >= view2.stats().maxRows) ops.pop();
    ops.push(focus);
  }
  if (treeOnly) {
    const b = selectedRecord?.bytes;
    const name = b && buffer(u322(b, 28));
    return { activeOp, latestCompiledOp, ops, selectedUnit: b ? { id: selectedId, root: u322(b, 36), name: name ? text(name.bytes) : null } : null };
  }
  const modulePage = initialized && s.M32_MODULE_PAGE !== void 0 ? u162(resident(s.M32_MODULE_PAGE, 2)) : 0;
  const modules = modulePage ? attempt(() => {
    const b = view2.read(modulePage, 0, 48), catalogueId = u322(b), r = record("V32", catalogueId), v = r ? vector(u322(r.bytes, 8)) : null;
    return { page: modulePage, catalogueId, frames: vector(u322(b, 4)), resultId: u322(b, 12), error: b[17], diagnosticWritten: !!b[18], entries: (v?.rows ?? []).map((row) => {
      const x2 = Uint8Array.from(row), name = buffer(u322(x2)), sv = record("V32", u322(x2, 4)), source = sv ? buffer(u322(sv.bytes, 8)) : null;
      return { name: name ? text(name.bytes) : "?", sourceId: sv ? u322(sv.bytes, 8) : null, length: source?.length ?? null };
    }), truncated: v?.truncated ?? false };
  }) : null;
  const units = [];
  let selectedUnit = null, values = [], functions = [], namespaces = [], buffers = [], vectors = [], execution = null, compiler = null;
  if (initialized) {
    const scanned = view2.scan("U32");
    for (const r of scanned.rows) {
      const b = r.bytes, name = buffer(u322(b, 28));
      units.push({ id: r.id, page: r.page, offset: r.offset, refcount: u322(b), name: name ? text(name.bytes) : "?", nameBufferId: u322(b, 28), entry: u322(b, 32), root: u322(b, 36), sourceId: u322(b, 24), padLayout: u322(b, 48), packageRegistry: u322(b, 52), anonymousPrototypes: u322(b, 60) });
    }
    const id = selectedId, unit = selectedRecord;
    selectedUnit = units.find((u) => u.id === id) ?? null;
    if (!selectedUnit && unit) {
      const b = unit.bytes, name = buffer(u322(b, 28));
      selectedUnit = { id, entry: u322(b, 32), root: u322(b, 36), name: name ? text(name.bytes) : "?" };
    }
    const c = context("CC32", roots.M32_COMPILER);
    if (x) {
      const b = x.bytes, svList = (id2) => {
        const r = record("V32", id2);
        return r ? vector(u322(r.bytes, 8)) : null;
      };
      execution = {
        id: x.id,
        page: x.page,
        unit: u322(b),
        currentOp: u322(b, 8),
        nextOp: u322(b, 12),
        busy: b[20],
        error: b[22],
        pad: u322(b, 128),
        global: u322(b, 132),
        arguments: u322(b, 408),
        cv: u322(b, 404),
        languagePhase: b[2116],
        evalDepth: u322(b, 2096),
        moduleRequest: u322(b, 2064),
        moduleMode: !!b[2068],
        values: svList(u322(b, 4)),
        calls: vector(u322(b, 400)),
        loops: vector(u322(b, 680)),
        locals: vector(u322(b, s.X32_LOCALS - 49152)),
        scopes: vector(u322(b, 136)),
        marks: vector(u322(b, 160))
      };
      execution.sorts = (execution.loops?.rows ?? []).flatMap((row) => {
        const frame = Uint8Array.from(row), stateId = u322(frame, 60);
        if ((frame[16] & 11) !== 10 || !stateId || s.PM32_BYTES === void 0) return [];
        const state2 = vector(stateId), bytes = state2 ? Uint8Array.from(state2.rows.flat()) : null;
        if (!bytes || bytes.length !== s.PM32_BYTES) return [{ stateId, partial: true }];
        return [{ stateId, partial: false, continuation: bytes[s.PM32_CONTINUE - s.PM32_ARRAY_A], firstVector: u322(bytes), secondVector: u322(bytes, 4), mergeStack: u322(bytes, 8), elements: u322(bytes, 16) }];
      });
    }
    if (c) {
      const b = c.bytes;
      const parser = attempt(() => {
        if (s.PS32_SPILLED !== void 0 && !b[s.PS32_SPILLED - 49152]) {
          const length = u322(b, s.PS32_CACHE - 49152);
          if (length > 16) throw Error("Parser inline state is being published");
          const n = Math.min(length, view2.stats().maxRows), start = s.PS32_INLINE - 49152;
          return { id: u322(b, 4), length, capacity: 16, width: 32, bufferId: 0, storage: "compiler-page", rows: Array.from({ length: n }, (_, i) => [...b.slice(start + i * 32, start + (i + 1) * 32)]), truncated: n < length };
        }
        return vector(u322(b, 4));
      });
      compiler = { id: c.id, page: c.page, unit: u322(b), lineDirected: s.CC59_LINE_ACTIVE !== void 0 && !!b[s.CC59_LINE_ACTIVE - 49152], status: b[12], error: b[13], busy: b[14], source: u322(b, 16), position: u322(b, 20), line: u322(b, 24), column: u322(b, 28), length: u322(b, 32), token: u322(b, 36), state: u162(b, 50), rule: u162(b, 52), parser };
    }
    for (const space of spaces) {
      const result = view2.scan(space), rows = result.rows;
      namespaces.push({ space, count: rows.length, recordBytes: rows.reduce((n, r) => n + r.bytes.length, 0), complete: result.complete });
      if (space === "BF") buffers = rows.map((r) => ({ id: r.id, length: u322(r.bytes, 4), capacity: u322(r.bytes, 8), pages: u322(r.bytes, 16), small: !!(r.bytes[20] & 1) }));
      if (space === "VC") vectors = rows.map((r) => ({ id: r.id, length: u322(r.bytes), capacity: u322(r.bytes, 4), width: u162(r.bytes, 12), bufferId: u322(r.bytes, 8) }));
      if (space === "V32") values = rows.map((r) => {
        const b = r.bytes, tag = b[0], pv = [2, 11].includes(tag) ? buffer(u322(b, 8), tag === 11 ? 0 : u322(b, 12), Math.min(u322(b, 16), 160)) : null;
        return {
          id: r.id,
          page: r.page,
          offset: r.offset,
          tag,
          flags: b[1],
          refcount: u322(b, 4),
          payload: u322(b, 8),
          extra: u322(b, 28),
          position: u322(b, 12),
          length: u322(b, 16),
          constantValueId: tag === 3 && b[1] & 4 ? u322(b, 8) : null,
          cachedPrototype: tag === 3 && !!(b[1] & 16),
          childPrototypes: tag === 10 ? u322(b, 28) : 0,
          nativeMethod: tag === 3 && b[1] & 64 ? [null, "UNIVERSAL::isa", "UNIVERSAL::can", "UNIVERSAL::VERSION", "UNIVERSAL::DOES", "Regexp::DESTROY", "version::normal", "version::numify", "version::stringify", "version::new", "version::parse", "utf8::is_utf8", "utf8::valid", "utf8::upgrade", "utf8::downgrade", "utf8::encode", "utf8::decode", "utf8::native_to_unicode", "utf8::unicode_to_native", "CORE::chr", "CORE::ord", "CORE::length", "CORE::index", "CORE::rindex", "CORE::substr", "builtin::blessed", "builtin::refaddr", "builtin::reftype", "builtin::weaken", "builtin::unweaken", "builtin::is_weak", "List::Util::bootstrap", "PerlIO::get_layers", "List::Util::first", "Internals::V", "Time::HiRes::time", "Time::HiRes::gettimeofday", "Time::HiRes::bootstrap", "CORE::time", "mro::get_linear_isa", "mro::bootstrap"][u322(b, 20)] ?? "unknown" : null,
          aliasKind: tag === 9 ? b[1] & 16 ? "vec" : "substr" : null,
          aux: u322(b, 20),
          numeric: numericValue(b),
          iv: u162(b, 8) << 16 >> 16,
          pendingRelease: u322(b, 4) === 0,
          classBufferId: u322(b, 4) ? u322(b, 24) : 0,
          className: u322(b, 4) && u322(b, 24) ? attempt(() => {
            const name = buffer(u322(b, 24));
            return name ? text(name.bytes) : null;
          }) : null,
          utf8: tag === 2 && !!(b[3] & 2),
          preview: pv ? tag === 2 && !(b[3] & 2) ? String.fromCharCode(...pv.bytes) : text(pv.bytes) : null,
          items: [3, 4, 6, 10, 12].includes(tag) && !(tag === 3 && b[1] & 4) ? vector(u322(b, 8)) : null
        };
      });
      if (space === "FN32") functions = rows.map((r) => {
        const b = r.bytes, anonymous = !!(u322(b, 24) & 1), nameId = u322(b, 4), name = anonymous && !nameId ? null : buffer(nameId);
        return { id: r.id, unit: u322(b), name: name ? text(name.bytes) : anonymous ? "(anonymous)" : "?", entry: u322(b, 12), root: u322(b, 16), flags: u322(b, 24), padLayout: u322(b, 44) };
      });
    }
  }
  const destructors = initialized && s.DT35_ROOT !== void 0 ? attempt(() => {
    const rows = [], seen = /* @__PURE__ */ new Set();
    let d = resident(s.DT35_ROOT, 128);
    while (u162(d) && rows.length < view2.stats().maxRows) {
      const page = u162(d);
      if (seen.has(page)) throw Error("Destructor snapshot cycle");
      seen.add(page);
      const saved = view2.read(page, 0, 4096);
      rows.push({
        page,
        objectId: u322(d, 4),
        classId: u322(d, 8),
        argumentId: u322(d, 16),
        suspendedUnit: u322(saved, s.M32_UNIT - 57344),
        suspendedExecution: u322(saved, s.M32_EXECUTION - 57344)
      });
      d = saved.slice(2560, 2688);
    }
    if (u162(d)) view2.issues.add("Destructor display limit reached");
    return rows;
  }) : [];
  const ramPages = memory.profile.ranges.find((r) => r.kind === "ram").count;
  const free = initialized ? u162(resident(s.MM_FREE_COUNT, 2)) : null;
  let rawMemory = null;
  if (raw) rawMemory = attempt(() => {
    if (raw.kind === "cpu") return { kind: "cpu", address: raw.address, bytes: [...memory.peekCpu(raw.address, Math.min(256, 65536 - raw.address))] };
    if (raw.kind === "physical") return { kind: "physical", page: raw.page, offset: raw.offset, bytes: [...memory.peekPhysical(raw.page, raw.offset, Math.min(256, 4096 - raw.offset))] };
    throw Error("Unknown raw memory view");
  });
  const regexPage = s.R36_ACTIVE_PAGE === void 0 ? 0 : u162(resident(s.R36_ACTIVE_PAGE, 2));
  const regex = regexPage ? attempt(() => {
    const b = view2.read(regexPage, 0, 160), mode = resident(s.R36_ACTIVE_MODE, 1)[0];
    return mode === 3 ? { page: regexPage, mode: "translate", position: u322(b, 84), sourceLength: u322(b, 8), program: null, arena: null } : { page: regexPage, mode: mode === 1 ? "compile" : "match", position: u322(b, 12), sourceLength: u322(b, 8), program: u322(b, 16), arena: u322(b, 128) };
  }) : null;
  const valueKinds = ["undef", "IV", "PV", "CV", "AV", "AELEM", "HV", "HELEM", "RV", "SUBSTR", "PAD", "GLOB", "REGEXP", "CAPTURE", "POS", "IV64", "UV64", "NV", "HINTS", "HINTELEM", "WARNINGS", "ALAST", "ERRNO", "DBARG", "IO", "LINE", "RECORD_SEPARATOR", "AUTOFLUSH", "STATUS", "INTERPRETER_STATE"].map((kind, tag) => {
    const rows = values.filter((v) => v.tag === tag);
    return {
      kind,
      count: rows.length,
      recordBytes: rows.length * 32,
      logicalStringBytes: tag === 2 ? rows.reduce((n, v) => n + v.length, 0) : 0,
      vectorUsedBytes: rows.reduce((n, v) => n + (v.items?.length ?? 0) * (v.items?.width ?? 0), 0),
      vectorCapacityBytes: rows.reduce((n, v) => n + (v.items?.capacity ?? 0) * (v.items?.width ?? 0), 0)
    };
  });
  return {
    initialized,
    roots,
    modules,
    destructors,
    regex,
    units,
    selectedUnit,
    activeOp,
    latestCompiledOp,
    generatedSource,
    ops,
    values,
    functions,
    namespaces,
    buffers,
    vectors,
    valueKinds,
    execution,
    compiler,
    issues: [...view2.issues],
    observationBudget: view2.stats(),
    rawMemory,
    pc: locateCode(image, memory, state.registers.pc),
    windows: memory.mapping.map((page, i) => ({ address: i * 4096, page, bytes: [...memory.peekPhysical(page, 0, 16)] })),
    capacity: {
      ramPages,
      ramBytes: ramPages * 4096,
      reservedPages: 17,
      freePages: free,
      dynamicPages: free !== null && free <= ramPages - 17 ? ramPages - 17 - free : null,
      residentBytes: image.placements.find((p) => p.section === "resident").bytes,
      codeBytes: image.kernel.bytes,
      tableBytes: image.parserTables.bytes
    }
  };
}

// tools/shared/bank-session.mjs
var SESSION_VERSION = 1;
var SNAPSHOT_VERSION = 2;
var DEFAULT_TSTATES = 1e9;
var internal = Symbol("verified runtime");
var equalBytes = (a, b) => a.length === b.length && a.every((n, i) => n === b[i]);
var integer = (v, max = Number.MAX_SAFE_INTEGER, min = 0) => Number.isSafeInteger(v) && v >= min && v <= max;
async function sha256(bytes) {
  return [...new Uint8Array(await crypto.subtle.digest("SHA-256", typeof bytes === "string" ? new TextEncoder().encode(bytes) : bytes))].map((b) => b.toString(16).padStart(2, "0")).join("");
}
function snapshotBoundary(machine) {
  const c = machine.cpu.getState();
  const reason = machine.done || machine.exitCode !== null ? "\u7D42\u4E86\u3057\u305F\u6A5F\u68B0\u306F\u4FDD\u5B58\u3067\u304D\u307E\u305B\u3093" : c.halted ? "HALT\u4E2D\u306F\u4FDD\u5B58\u3067\u304D\u307E\u305B\u3093" : c.iff1 || c.iff2 || c.pendingNmi || c.pendingInt ? "\u5272\u308A\u8FBC\u307F\u304C\u6709\u52B9\u307E\u305F\u306F\u4FDD\u7559\u4E2D\u3067\u3059" : c.queueDepth ? "\u547D\u4EE4\u306E\u9014\u4E2D\u3067\u3059\u3002\u547D\u4EE4\u5883\u754C\u307E\u3067\u9032\u3081\u308B\u3068\u4FDD\u5B58\u3067\u304D\u307E\u3059" : machine.options.readIo ? "\u4FDD\u5B58\u306B\u5BFE\u5FDC\u3057\u3066\u3044\u306A\u3044\u5916\u90E8\u88C5\u7F6E\u3067\u3059" : null;
  return { available: reason === null, reason, queueDepth: c.queueDepth };
}
async function prepare(metadata2, imageText2, sources, options) {
  if (metadata2?.version !== SESSION_VERSION || metadata2.machine !== "perl-computer" || metadata2.abi !== CURRENT_BANK_ABI || typeof imageText2 !== "string") throw Error("Unsupported machine/metadata/ABI");
  if (await sha256(imageText2) !== metadata2.imageSha256) throw Error("Runtime image SHA-256 mismatch");
  const image = JSON.parse(imageText2);
  if (!image.kernel || image.kernel.minimumRamPages !== 17 || image.abi !== metadata2.abi) throw Error("Unsupported runtime configuration");
  if (image.symbols) Object.freeze(image.symbols);
  for (const section of image.kernel.sections ?? []) if (section.codeSymbols) Object.freeze(section.codeSymbols);
  const ramPages = options.ramPages ?? 256, maxTstates = options.maxTstates ?? DEFAULT_TSTATES, sliceTstates = options.sliceTstates ?? 25e3, traceLimit = options.traceLimit ?? 4096;
  if (!integer(ramPages, 32768, 17)) throw Error("Installed RAM must be 17..32768 pages; 17 is the structural minimum, not program capacity");
  if (!integer(maxTstates, Number.MAX_SAFE_INTEGER, 1) || !integer(sliceTstates, 1e6, 1) || !integer(traceLimit, 1e6)) throw Error("Invalid execution/observation budget");
  const memory = loadBankImage(image, { ramPages });
  if (!Array.isArray(sources) || !sources.length) throw Error("At least one named byte source is required");
  let end = 0;
  const inputs = [];
  for (const source of sources) if (!["run", "module"].includes(source?.kind ?? "run")) throw Error("Unknown source kind");
  const ordered = [...sources.filter((s) => s.kind === "module"), ...sources.filter((s) => s.kind !== "module")];
  for (const [index, source] of ordered.entries()) {
    if (typeof source?.name !== "string" || !(source.bytes instanceof Uint8Array)) throw Error("Source requires a name and Uint8Array");
    const bytes = source.bytes.slice(), nameBytes = new TextEncoder().encode(source.name);
    if (nameBytes.length > 4294967295 || bytes.length > 4294967295) throw Error("Source length exceeds u32");
    const kind = source.kind ?? "run";
    end += 9 + nameBytes.length + bytes.length;
    inputs.push({ index, kind, name: source.name, bytes, sha256: await sha256(bytes), frameEnd: end });
  }
  const storage = new StorageDevice(options.storageBytes ?? new Uint8Array(), { readOnly: options.storageReadOnly ?? false });
  const stdin = new StandardInput(options.stdinBytes ?? new Uint8Array());
  return { metadata: structuredClone(metadata2), image, imageText: imageText2, inputs, memory, storage, stdin, options: { ramPages, maxTstates, sliceTstates, traceLimit } };
}
var ExecutionSession = class _ExecutionSession {
  constructor(token, prepared) {
    if (token !== internal) throw Error("Use ExecutionSession.create to verify the image before execution");
    Object.assign(this, prepared);
    this.associations = [];
    this.machine = new PerlComputer({ memory: this.memory, input: new ByteInput(encodeSources(this.inputs)), storage: this.storage, stdin: this.stdin, maxTstates: this.options.maxTstates, traceLimit: this.options.traceLimit, observePhase: this.onPhase });
    this.status = "ready";
    this.pauseReason = null;
    this.mode = "run";
    this.targetTrace = 0;
    this.targetPhase = 0;
  }
  static async create(metadata2, imageText2, sources, options = {}) {
    return new _ExecutionSession(internal, await prepare(metadata2, imageText2, sources, options));
  }
  onPhase = (event) => {
    if (event.phase !== 1) return;
    const m = this.machine, s = this.image.kernel.symbols;
    const unitId = u322(m.memory.peekPhysical(14, s.M32_UNIT & 4095, 4));
    if (!unitId || this.associations.some((a) => a.unitId === unitId)) return;
    const size = this.inputs.reduce((n, i) => Math.max(n, i.bytes.length + new TextEncoder().encode(i.name).length), 0);
    const view2 = createDisplayReader(m.memory, s, { maxBytes: Math.max(262144, size * 4 + 65536), maxSteps: Math.max(8192, Math.ceil(size / 4096) * 20 + 1024) });
    const unit = view2.record("U32", unitId);
    if (!unit) return;
    const name = view2.buffer(u322(unit.bytes, 28), 0, size), data = view2.buffer(u322(unit.bytes, 24), 0, size);
    if (!name || !data || name.truncated || data.truncated) return;
    const filename = new TextDecoder().decode(name.bytes);
    const input = this.inputs.findLast((i) => i.frameEnd <= m.input.position && i.name === filename && equalBytes(i.bytes, data.bytes));
    if (input) this.associations.push({ unitId, inputIndex: input.index, sha256: input.sha256, frameEnd: input.frameEnd, tstates: event.tstates });
  };
  start(mode = "run") {
    if (this.machine.done) return;
    if (!["run", "compile", "op", "boundary", "tstate", "stdout-line", "op-or-stdout"].includes(mode)) throw Error("Unknown execution mode");
    this.mode = mode;
    this.pauseReason = null;
    this.status = "running";
    this.targetTrace = this.machine.traceCount + 1;
    this.targetPhase = this.machine.phases.filter((p) => p.phase === 2).length + 1;
    this.targetTstate = this.machine.cpu.getState().tstates + 1;
    this.stdoutStart = this.machine.stdout.length;
  }
  reachedTarget = (m) => this.mode === "op-or-stdout" ? m.traceCount >= this.targetTrace || m.stdout.length > this.stdoutStart : this.mode === "stdout-line" ? m.stdout.length > this.stdoutStart && m.stdout.at(-1) === 10 : this.mode === "compile" ? m.phases.filter((p) => p.phase === 2).length >= this.targetPhase : this.mode === "op" ? m.traceCount >= this.targetTrace : this.mode === "boundary" ? snapshotBoundary(m).available : this.mode === "tstate" ? m.cpu.getState().tstates >= this.targetTstate : false;
  advance() {
    if (this.status !== "running") return;
    const eventMode = this.mode === "compile" || this.mode === "op" || this.mode === "stdout-line" || this.mode === "op-or-stdout";
    this.machine.advance(
      this.options.sliceTstates,
      this.mode === "run" || eventMode ? void 0 : this.reachedTarget,
      eventMode ? this.reachedTarget : void 0
    );
    if (this.machine.done) this.status = this.machine.termination;
    else if (this.reachedTarget(this.machine)) {
      this.status = "paused";
      this.pauseReason = this.mode;
      if (this.mode === "op-or-stdout") {
        this.pauseReason = this.machine.stdout.length === this.stdoutStart ? "op" : this.machine.stdout.at(-1) === 10 ? "stdout-line" : "stdout-byte";
      }
    }
  }
  pause() {
    if (this.status === "running") {
      this.status = "paused";
      this.pauseReason = "manual";
    }
  }
  stop() {
    this.machine.stop();
    this.status = this.machine.termination;
    this.pauseReason = null;
  }
  reset() {
    this.machine.reset();
    this.associations = [];
    this.status = "ready";
    this.pauseReason = null;
    this.mode = "run";
  }
  observe(options = {}) {
    const m = this.machine, c = m.cpu.getState();
    return {
      version: SESSION_VERSION,
      status: this.status,
      mode: this.mode,
      pauseReason: this.pauseReason,
      phase: m.phase,
      tstates: c.tstates,
      registers: c.registers,
      shadowRegisters: c.shadowRegisters,
      snapshot: snapshotBoundary(m),
      stdout: new TextDecoder().decode(Uint8Array.from(m.stdout)),
      stderr: new TextDecoder().decode(Uint8Array.from(m.stderr)),
      stdoutBytes: [...m.stdout],
      stderrBytes: [...m.stderr],
      exitCode: m.exitCode,
      termination: m.termination,
      fault: m.fault,
      maxTstates: m.options.maxTstates,
      trace: structuredClone(m.trace),
      traceCount: m.traceCount,
      traceTruncated: m.traceCount > m.trace.length,
      phases: structuredClone(m.phases),
      memoryWrites: m.memoryWrites,
      bankWrites: m.bankWrites,
      ioReads: m.ioReads,
      cpuStackBytes: m.minSp <= 65534 ? 65534 - m.minSp : 0,
      storage: { capacity: m.storage.bytes.length, address: m.storage.address, error: m.storage.error, readOnly: m.storage.readOnly },
      stdin: { length: m.stdin.bytes.length, position: m.stdin.position, closed: m.stdin.closed },
      input: { position: m.input.position, length: m.input.bytes.length, sources: this.inputs.map(({ bytes, ...i }) => ({ ...i, length: bytes.length })), associations: structuredClone(this.associations) },
      build: { imageSha256: this.metadata.imageSha256, abi: this.metadata.abi, perl: this.metadata.perl },
      ...observeBank(m, this.image, options)
    };
  }
  async save() {
    if (this.status === "running") throw Error("Pause before saving");
    const boundary = snapshotBoundary(this.machine);
    if (!boundary.available) throw Error(boundary.reason);
    const machine = this.machine.snapshot();
    machine.memory.pages = machine.memory.pages.map((p) => ({ ...p, bytes: hex(p.bytes) }));
    machine.input.bytes = hex(machine.input.bytes);
    machine.observation.writes = [...machine.observation.writes];
    machine.storage.bytes = hex(machine.storage.bytes);
    machine.stdin.bytes = hex(machine.stdin.bytes);
    const payload = {
      version: SNAPSHOT_VERSION,
      machineVersion: 5,
      abi: CURRENT_BANK_ABI,
      imageSha256: this.metadata.imageSha256,
      notices: this.metadata.notices,
      options: this.options,
      sources: this.inputs.map((i) => ({ name: i.name, kind: i.kind, bytes: hex(i.bytes), sha256: i.sha256 })),
      associations: structuredClone(this.associations),
      machine
    };
    const data = JSON.stringify(payload);
    return JSON.stringify({ format: "z80perl-machine-snapshot", version: SNAPSHOT_VERSION, sha256: await sha256(data), data }) + "\n";
  }
  static async restore(metadata2, imageText2, savedText) {
    const envelope = JSON.parse(savedText);
    if (envelope?.format !== "z80perl-machine-snapshot" || envelope.version !== SNAPSHOT_VERSION || typeof envelope.data !== "string" || await sha256(envelope.data) !== envelope.sha256) throw Error("Invalid snapshot envelope or SHA-256");
    const p = JSON.parse(envelope.data);
    if (p.version !== SNAPSHOT_VERSION || p.machineVersion !== 5 || p.abi !== CURRENT_BANK_ABI || p.imageSha256 !== metadata2.imageSha256 || !Array.isArray(p.sources)) throw Error("Snapshot machine/image/ABI mismatch");
    const sources = p.sources.map((s) => ({ name: s.name, kind: s.kind, bytes: unhex(s.bytes) }));
    const storageBytes = unhex(p.machine?.storage?.bytes), stdinBytes = unhex(p.machine?.stdin?.bytes);
    const session2 = await _ExecutionSession.create(metadata2, imageText2, sources, { ...p.options, storageBytes, stdinBytes, storageReadOnly: p.machine?.storage?.readOnly });
    if (p.notices) session2.metadata.notices = { ...p.notices, ...metadata2.notices };
    if (session2.inputs.some((i, n) => i.sha256 !== p.sources[n].sha256)) throw Error("Snapshot source hash mismatch");
    const saved = p.machine;
    validateCpu(saved?.cpu);
    if (saved.version !== 5 || saved.options?.maxTstates !== session2.options.maxTstates || saved.options?.traceLimit !== session2.options.traceLimit) throw Error("Snapshot execution configuration mismatch");
    if (JSON.stringify(saved.memory?.profile) !== JSON.stringify(session2.machine.memory.profile)) throw Error("Snapshot installed memory mismatch");
    if (!Array.isArray(saved.memory.pages) || saved.memory.pages.length !== session2.machine.memory.profile.ranges.reduce((n, r) => n + r.count, 0)) throw Error("Snapshot page count mismatch");
    saved.memory.pages = saved.memory.pages.map((p2) => ({ ...p2, bytes: unhex(p2.bytes, 4096) }));
    for (const page of saved.memory.pages) if (page.id >= 32768 && !equalBytes(page.bytes, session2.machine.memory.peekPhysical(page.id))) throw Error("Snapshot ROM differs from the configured image");
    saved.input.bytes = unhex(saved.input.bytes);
    saved.storage.bytes = storageBytes;
    saved.stdin.bytes = stdinBytes;
    if (!equalBytes(saved.input.bytes, session2.machine.input.bytes)) throw Error("Snapshot input differs from source frames");
    validateObservation(saved.observation, saved.cpu.tstates, session2.options.traceLimit);
    saved.observation.writes = new Map(saved.observation.writes);
    if (!Array.isArray(p.associations)) throw Error("Invalid source/unit associations");
    const seen = /* @__PURE__ */ new Set();
    for (const a of p.associations) {
      const i = session2.inputs[a.inputIndex];
      if (!integer(a.unitId, 4294967295, 1) || seen.has(a.unitId) || !i || i.frameEnd !== a.frameEnd || i.sha256 !== a.sha256 || a.frameEnd > saved.input.position || !integer(a.tstates, saved.cpu.tstates)) throw Error("Invalid source/unit association");
      seen.add(a.unitId);
    }
    session2.machine = PerlComputer.restore(saved);
    session2.memory = session2.machine.memory;
    session2.storage = session2.machine.storage;
    session2.stdin = session2.machine.stdin;
    session2.machine.options.observePhase = session2.onPhase;
    session2.associations = structuredClone(p.associations);
    session2.status = "paused";
    session2.pauseReason = "restored";
    return session2;
  }
};
function hex(bytes) {
  return [...bytes].map((b) => b.toString(16).padStart(2, "0")).join("");
}
function unhex(value, length = null) {
  if (typeof value !== "string" || value.length % 2 || !/^[0-9a-f]*$/.test(value) || length !== null && value.length !== length * 2) throw Error("Invalid snapshot byte string");
  return Uint8Array.from(value.match(/../g) ?? [], (b) => parseInt(b, 16));
}
function validateCpu(c) {
  if (!c || !integer(c.tstates) || c.queueDepth !== 0 || c.iff1 !== false || c.iff2 !== false || c.pendingNmi !== false || c.pendingInt !== false || c.halted !== false || !integer(c.im, 2) || c.pendingIntDataBus !== void 0 && !integer(c.pendingIntDataBus, 255)) throw Error("Invalid snapshot CPU boundary");
  for (const k of ["a", "f", "b", "c", "d", "e", "h", "l", "ix", "iy", "sp", "pc", "i", "r"]) if (!integer(c.registers?.[k], ["ix", "iy", "sp", "pc"].includes(k) ? 65535 : 255)) throw Error("Invalid snapshot CPU register");
  for (const k of ["a", "f", "b", "c", "d", "e", "h", "l"]) if (!integer(c.shadowRegisters?.[k], 255)) throw Error("Invalid snapshot shadow register");
}
function validateObservation(o, tstates, traceLimit) {
  if (!o) throw Error("Missing snapshot observation");
  for (const k of ["stdout", "stderr"]) if (!Array.isArray(o[k]) || o[k].some((b) => !integer(b, 255))) throw Error("Invalid snapshot output bytes");
  for (const k of ["traceLow", "traceUpper", "traceTop", "phase"]) if (!integer(o[k], 255)) throw Error("Invalid snapshot port latch");
  for (const k of ["traceCount", "memoryWrites", "bankWrites", "ioReads"]) if (!integer(o[k])) throw Error("Invalid snapshot counter");
  if (!integer(o.minSp, 65536) || o.exitCode !== null) throw Error("Invalid snapshot termination state");
  for (const k of ["trace", "io", "phases"]) {
    if (!Array.isArray(o[k]) || k !== "phases" && o[k].length > traceLimit) throw Error("Invalid snapshot trace");
    let previous = 0;
    for (const r of o[k]) {
      if (!integer(r.tstates, tstates, previous)) throw Error("Invalid snapshot trace time");
      previous = r.tstates;
      if (k === "trace" && (!integer(r.id, 4294967295) || !integer(r.pc, 65535) || !integer(r.cpuSp, 65535))) throw Error("Invalid snapshot OP trace");
      if (k === "phases" && !integer(r.phase, 255)) throw Error("Invalid snapshot phase");
      if (k === "io" && (r.kind !== "io-write" || !integer(r.address, 65535) || !integer(r.port, 255) || !integer(r.value, 255) || !integer(r.pc, 65535) || !Array.isArray(r.mapping) || r.mapping.length !== 16 || r.mapping.some((p) => !integer(p, 65535)))) throw Error("Invalid snapshot I/O trace");
    }
  }
  if (o.trace.length > o.traceCount || !Array.isArray(o.writes) || o.writes.some((r) => !Array.isArray(r) || r.length !== 2 || !integer(r[0], 268435455) || !integer(r[1], Number.MAX_SAFE_INTEGER, 1)) || new Set(o.writes.map((r) => r[0])).size !== o.writes.length) throw Error("Invalid snapshot write counts");
}

// web/op-name.mjs
var opNames = ["?", "CONST", "PRINT", "PADSV", "GVSV", "DECLARE", "SASSIGN", "ADD", "SUBTRACT", "MULTIPLY", "DIVIDE", "POSITIVE", "NEGATE", "INC", "DEC", "ENTER", "LEAVE", "EQ", "NE", "LT", "LE", "GT", "GE", "COND_EXPR", "NULL", "WARN", "DIE", "CONCAT", "INTERPOLATE", "DISCARD", "ENTERSUB", "RETURN", "LEAVESUB", "ANONCODE", "CALLREF", "AND", "OR", "DOR", "NOT", "DEFINED", "NCMP", "SEQ", "SNE", "SLT", "SLE", "SGT", "SGE", "SCMP", "SELECT", "JOIN", "AV", "AELEM", "ALAST", "MARK", "LIST", "AVREF", "LVALUE", "STORE", "LASSIGN", "FREEZE", "APUSH", "APOP", "DUP", "SCALAR", "WANTARRAY", "LOOP_ENTER", "ITER", "LOOP_EXIT", "LOOP_CONTROL", "HV", "HELEM", "HVREF", "KEYS", "VALUES", "EXISTS", "DELETE", "RV2SV", "RV2AV", "RV2HV", "REFGEN", "ANONAV", "ANONHV", "REF", "AELEM_REF", "HELEM_REF", "CODEREF", "EXISTS_REF", "DELETE_REF", "LENGTH", "INDEX", "SUBSTR", "STRING_JOIN", "LIST_ENTER", "LIST_STEP", "LIST_CAPTURE", "DRAFT_IV", "GLOB", "BLESS", "METHOD", "CALLER", "REQUIRE", "ENTERTRY", "LEAVETRY", "PHASE", "DO_CAPTURE", "ENTERDO", "LEAVEDO", "ASLICE", "HSLICE", "LSLICE", "SLICE_SOURCE", "REPEAT", "RANGE", "FLIP", "FLOP", "BIT_AND", "BIT_OR", "BIT_XOR", "COMPLEMENT", "LEFT_SHIFT", "RIGHT_SHIFT", "ORD", "CHR", "VEC", "SPRINTF", "PACK", "UNPACK", "RV2CV", "AMP_CALL", "GOTO", "GLOB_SLOT", "DEFINED_CV", "REGCOMP", "MATCH", "REGEX_VALUE", "POS", "SPLIT", "SUBST", "SUBSTCONT", "TRANS", "ENTEREVAL", "RAND", "SRAND", "OPEN", "CLOSE", "READ", "SEEK", "TELL", "EOF", "BINMODE", "PRINT_FILE", "READLINE", "SELECT_IO", "FILENO", "FILETEST", "LABEL", "GOTO_LABEL", "TIE", "TIED", "UNTIE", "CHOMP", "UNDEF_CV", "TIME", "SLEEP", "UC", "REVERSE", "EXIT", "ALARM", "LC", "CHOP", "XOR", "WAIT", "QUOTEMETA", "UCFIRST"];
var opName = (op) => op?.kind === 89 && op.flags & 1 ? "RINDEX" : opNames[op?.kind] ?? "?";

// web/op-inspection.mjs
var limit = 6;
var decoder = new TextDecoder();
var words = (s) => new Set(s.split(" "));
var binary = words("ADD SUBTRACT MULTIPLY DIVIDE CONCAT EQ NE LT LE GT GE NCMP SEQ SNE SLT SLE SGT SGE SCMP BIT_AND BIT_OR BIT_XOR LEFT_SHIFT RIGHT_SHIFT XOR");
var unary = words("POSITIVE NEGATE NOT DEFINED DUP LENGTH REF REFGEN RV2SV RV2AV RV2HV REQUIRE COND_EXPR SELECT AND OR DOR APOP COMPLEMENT ORD CHR POS REGCOMP ENTEREVAL FILETEST TIED UC LC UCFIRST QUOTEMETA PHASE");
var counted = words("INTERPOLATE BLESS INDEX RINDEX SUBSTR SPLIT OPEN CLOSE READ SEEK TELL EOF BINMODE READLINE SELECT_IO FILENO EXIT RAND SRAND");
var marked = words("LIST RETURN ENTERSUB CALLREF METHOD STRING_JOIN ANONAV ANONHV APUSH SPRINTF PACK PRINT_FILE REVERSE CHOP CHOMP");
var elements = words("AELEM HELEM EXISTS DELETE");
var refElements = words("AELEM_REF HELEM_REF EXISTS_REF DELETE_REF");
var bindings = words("PADSV GVSV DECLARE SASSIGN LVALUE AV AVREF ALAST AELEM HV HVREF HELEM KEYS VALUES EXISTS DELETE");
var kindNames = ["undef", "\u6574\u6570", "\u6587\u5B57\u5217", "\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3", "\u914D\u5217", "\u914D\u5217\u8981\u7D20", "\u30CF\u30C3\u30B7\u30E5", "\u30CF\u30C3\u30B7\u30E5\u8981\u7D20", "\u53C2\u7167", "\u90E8\u5206\u6587\u5B57\u5217", "\u30EC\u30AD\u30B7\u30AB\u30EB\u5909\u6570\u306E\u683C\u7D0D\u9818\u57DF", "\u578B\u30B0\u30ED\u30D6", "\u6B63\u898F\u8868\u73FE", "\u6B63\u898F\u8868\u73FE\u306E\u6355\u6349", "\u7167\u5408\u4F4D\u7F6E", "\u6574\u6570", "\u7B26\u53F7\u306A\u3057\u6574\u6570", "\u6D6E\u52D5\u5C0F\u6570\u70B9\u6570", "\u30B3\u30F3\u30D1\u30A4\u30EB\u6642\u306E\u8A2D\u5B9A", "\u30B3\u30F3\u30D1\u30A4\u30EB\u6642\u306E\u8A2D\u5B9A\u5024", "\u8B66\u544A\u8A2D\u5B9A", "\u914D\u5217\u306E\u672B\u5C3E\u306E\u6DFB\u5B57", "\u30A8\u30E9\u30FC\u756A\u53F7", "\u547C\u3073\u51FA\u3057\u5F15\u6570", "\u30D5\u30A1\u30A4\u30EB\u30CF\u30F3\u30C9\u30EB", "\u884C\u756A\u53F7", "\u5165\u529B\u30EC\u30B3\u30FC\u30C9\u533A\u5207\u308A", "\u51FA\u529B\u306E\u81EA\u52D5\u30D5\u30E9\u30C3\u30B7\u30E5", "\u7D42\u4E86\u72B6\u614B", "\u30A4\u30F3\u30BF\u30D7\u30EA\u30BF\u306E\u72B6\u614B"];
function readOp(view2, id) {
  const b = view2.record("O32", id)?.bytes;
  return b && { id, kind: u162(b), flags: u162(b, 2), child: u322(b, 8), sibling: u322(b, 12), operand: u322(b, 16), aux: u322(b, 24), slot: u322(b, 28) };
}
function rowAt(view2, vectorId, index, width) {
  const v = view2.vector(vectorId, index);
  if (!v || v.width !== width || index >= v.length) return null;
  return Uint8Array.from(v.rows[index - Math.min(index, v.length - v.rows.length)]);
}
function bufferText(view2, id, utf8 = true) {
  const b = view2.buffer(id, 0, 120);
  if (!b) return "\uFF08\u8AAD\u307F\u53D6\u308A\u4E0D\u53EF\uFF09";
  return (utf8 ? decoder.decode(b.bytes) : String.fromCharCode(...b.bytes)) + (b.truncated ? "\u2026" : "");
}
function valueText(view2, id, depth = 0) {
  if (!id) return "undef";
  const b = view2.record("V32", id)?.bytes;
  if (!b) return "\uFF08\u5024\u3092\u8AAD\u307F\u53D6\u308C\u307E\u305B\u3093\uFF09";
  const tag = b[0], payload = u322(b, 8);
  if (tag === 0) return "undef";
  if (tag === 1) return b[1] & 1 ? '""\uFF08\u507D\uFF09' : String(u162(b, 8) << 16 >> 16) + (b[1] & 2 ? "E0" : "");
  if (tag >= 15 && tag <= 17) return numericValue(b).text + (b[1] & 2 ? "E0" : "");
  if (tag === 2) {
    const length = u322(b, 16);
    if (!length) return '""';
    const count = Math.min(length, 120);
    const pv = view2.buffer(payload, u322(b, 12), count);
    if (!pv || pv.bytes.length !== count) return "\uFF08\u6587\u5B57\u5217\u3092\u8AAD\u307F\u53D6\u308C\u307E\u305B\u3093\uFF09";
    const str = b[3] & 2 ? new TextDecoder().decode(pv.bytes, { stream: count < length }) : String.fromCharCode(...pv.bytes);
    return JSON.stringify(str) + (count < length ? "\u2026" : "");
  }
  if (tag === 8 && !depth) {
    const target = view2.record("V32", payload)?.bytes;
    const cls = target && u322(target, 24);
    return (cls ? bufferText(view2, cls) + " \u306E\u30AA\u30D6\u30B8\u30A7\u30AF\u30C8" : "\u53C2\u7167") + " \u2192 " + valueText(view2, payload, depth + 1);
  }
  if ((tag === 4 || tag === 6) && depth < 2) {
    const items = view2.vector(payload);
    if (items && items.width === (tag === 4 ? 4 : 8)) {
      const sample = items.rows.slice(0, 3).map((row) => {
        const bytes = Uint8Array.from(row);
        if (tag === 4) return valueText(view2, u322(bytes), 2);
        const key = u322(bytes), utf8 = !!(view2.record("BF", key)?.bytes[20] & 2);
        return JSON.stringify(bufferText(view2, key, utf8)) + " => " + valueText(view2, u322(bytes, 4), 2);
      });
      if (items.length > sample.length) sample.push("\u2026");
      return tag === 4 ? "[" + sample.join(", ") + "]" : "{" + sample.join(", ") + "}";
    }
  }
  return (kindNames[tag] ?? "\u5024") + " #" + id;
}
function binding(view2, op, unit) {
  const name = opName(op);
  if (!op.operand || !(bindings.has(name) || (name === "INC" || name === "DEC") && !(op.flags & 8))) return null;
  if (op.flags & 128 && !["PADSV", "GVSV", "DECLARE", "SASSIGN", "LVALUE"].includes(name)) return null;
  const b = view2.record("B32", op.operand)?.bytes;
  return b && u322(b, 16) === unit ? { name: bufferText(view2, u322(b)), flags: b[12] } : null;
}
function staticOperand(view2, op, unit) {
  if (opName(op) === "CONST") return valueText(view2, op.operand);
  return binding(view2, op, unit)?.name ?? null;
}
function staticValue(view2, op, unit) {
  return staticOperand(view2, op, unit) ?? opName(op) + " (#" + op.id + ")";
}
function stackRange(view2, op, context, length) {
  const name = opName(op);
  let count;
  if (binary.has(name) || name === "STORE" || name === "UNPACK" || refElements.has(name)) count = 2;
  else if (elements.has(name)) count = op.flags & 128 ? 2 : 1;
  else if (name === "MATCH") count = op.flags & 1 ? 1 : 2;
  else if (name === "VEC") count = 3;
  else if (unary.has(name) || name === "SASSIGN" || name === "DECLARE" && op.flags & 1 || (name === "INC" || name === "DEC") && op.flags & 8) count = 1;
  else if (counted.has(name)) count = op.operand;
  else if (["PRINT", "WARN", "DIE", "DISCARD"].includes(name) && !(op.flags & 16)) count = name === "DISCARD" ? 1 : op.operand;
  else if (marked.has(name) || ["PRINT", "WARN", "DIE", "DISCARD"].includes(name)) {
    const marks = view2.vector(u322(context, 160), Infinity);
    if (!marks?.rows.length || marks.width !== 4) return null;
    const mark = u322(Uint8Array.from(marks.rows.at(-1)));
    count = length - mark + (name === "CALLREF" ? 1 : 0);
  } else return null;
  const start = length - count;
  return count >= 0 && start >= u322(context, 16) ? { start, count } : null;
}
function stackLabel(name, i, count) {
  if (binary.has(name)) return i === 0 ? "\u5DE6\u8FBA" : "\u53F3\u8FBA";
  if (name === "PRINT") return "\u51FA\u529B\u3059\u308B\u5024 " + (i + 1);
  if (name === "DECLARE") return "\u521D\u671F\u5024";
  if (name === "SASSIGN") return "\u4EE3\u5165\u3059\u308B\u5024";
  if (name === "UNPACK") return ["\u30C6\u30F3\u30D7\u30EC\u30FC\u30C8", "\u30D0\u30A4\u30C8\u5217"][i];
  if (name === "VEC") return ["\u6587\u5B57\u5217", "\u4F4D\u7F6E", "\u30D3\u30C3\u30C8\u5E45"][i];
  if (name === "SUBSTR") return ["\u6587\u5B57\u5217", "\u958B\u59CB\u4F4D\u7F6E", "\u9577\u3055", "\u7F6E\u304D\u63DB\u3048\u308B\u6587\u5B57\u5217"][i];
  if (name === "INDEX" || name === "RINDEX") return ["\u5BFE\u8C61\u306E\u6587\u5B57\u5217", "\u691C\u7D22\u3059\u308B\u6587\u5B57\u5217", "\u958B\u59CB\u4F4D\u7F6E"][i];
  if (name === "BLESS") return ["\u53C2\u7167", "\u30AF\u30E9\u30B9\u540D"][i];
  if (name === "STRING_JOIN") return i === 0 ? "\u533A\u5207\u308A\u6587\u5B57" : "\u3064\u306A\u3050\u5024 " + i;
  if (name === "ENTERSUB") return "\u5F15\u6570 " + (i + 1);
  if (name === "MATCH") return i === count - 1 ? "\u6B63\u898F\u8868\u73FE" : "\u5BFE\u8C61\u306E\u6587\u5B57\u5217";
  if (name === "PRINT_FILE") return i === 0 ? "\u51FA\u529B\u5148" : "\u51FA\u529B\u3059\u308B\u5024 " + i;
  if (elements.has(name) || refElements.has(name)) return i === count - 1 ? name.startsWith("AELEM") ? "\u6DFB\u5B57" : "\u30AD\u30FC" : "\u5BFE\u8C61\u306E\u5024";
  if (name === "APUSH" && i === count - 1 || name === "APOP") return "\u5BFE\u8C61\u306E\u914D\u5217";
  if (name === "METHOD" && i < 2) return ["\u30E1\u30BD\u30C3\u30C9\u540D", "\u547C\u3073\u51FA\u3057\u5BFE\u8C61"][i];
  if (name === "CALLREF" && i === 0) return "\u547C\u3073\u51FA\u3059\u95A2\u6570";
  if (name === "REQUIRE") return "\u8AAD\u307F\u8FBC\u3080\u5BFE\u8C61";
  return count === 1 ? "\u5BFE\u8C61\u306E\u5024" : "\u5024 " + (i + 1);
}
function inspectOp(session2, expected, tstates) {
  const { machine, image } = session2, unit = expected.unit;
  const view2 = createDisplayReader(machine.memory, image.kernel.symbols, { maxRows: limit, maxSteps: 1400, maxBytes: 4e4 });
  const op = readOp(view2, expected.id), owner = view2.record("U32", unit)?.bytes;
  const slot = op && owner && rowAt(view2, u322(owner, 4), op.slot, 4);
  if (!slot || u322(slot) !== op.id || op.kind !== expected.kind || op.flags !== expected.flags || op.operand !== expected.operand) return null;
  const name = opName(op), fields = [], expressions = [], inputs = [];
  const named = binding(view2, op, unit);
  if (name === "CONST") fields.push(["\u5B9A\u6570", valueText(view2, op.operand)]);
  if (named) fields.push(["\u5909\u6570", named.name]);
  if (name === "ENTER") fields.push(["\u958B\u59CB\u3059\u308B\u30B9\u30B3\u30FC\u30D7", "#" + op.operand]);
  if (["COND_EXPR", "SELECT", "AND", "OR", "DOR"].includes(name) && op.operand) fields.push(["\u5206\u5C90\u5148\u306EOP", "#" + op.operand]);
  if (name === "ENTERSUB" || name === "CODEREF") {
    const fn = view2.record("FN32", op.operand)?.bytes;
    if (fn && u322(fn) === unit) fields.push(["\u95A2\u6570\u540D", bufferText(view2, u322(fn, 4))]);
  }
  const seen = /* @__PURE__ */ new Set();
  function children(id, flatten) {
    while (id && !seen.has(id) && seen.size < limit + 2 && expressions.length < limit) {
      seen.add(id);
      const child = readOp(view2, id);
      if (!child) break;
      if (flatten && opName(child) === "LIST" && child.child) children(child.child, false);
      else expressions.push(staticValue(view2, child, unit));
      id = child.sibling;
    }
    if (id && expressions.at(-1) !== "\u2026") expressions.push("\u2026");
  }
  children(op.child, true);
  let active = false;
  if (session2.status === "paused" && session2.pauseReason === "op" && machine.cpu.getState().tstates === tstates) {
    const symbols = image.kernel.symbols;
    const x = view2.record("X32", u322(view2.resident(symbols.M32_EXECUTION, 4)))?.bytes;
    const ctx = x && view2.attempt(() => view2.read(u162(x), 0, 412));
    if (ctx && u322(ctx) === unit && u322(ctx, 8) === op.id) {
      active = true;
      if (named && name !== "DECLARE") {
        if (named.flags & 8) fields.push(["\u3053\u306E\u547C\u3073\u51FA\u3057\u306E\u5F15\u6570", u322(ctx, 408) ? valueText(view2, u322(ctx, 408)) : "[]"]);
        else if (named.flags & 1 && op.aux) {
          const gv = view2.record("V32", op.aux)?.bytes;
          const slots = gv?.[0] === 11 && view2.record("V32", u322(gv, 12))?.bytes;
          const index = named.flags & 4 ? 2 : named.flags & 2 ? 1 : 0;
          const row = slots?.[0] === 4 && rowAt(view2, u322(slots, 8), index, 4);
          if (row) fields.push(["\u5B9F\u884C\u76F4\u524D\u306E\u5909\u6570\u306E\u5024", valueText(view2, u322(row))]);
        } else if (op.aux) {
          const pad = view2.record("V32", u322(ctx, 128))?.bytes;
          const row = pad && rowAt(view2, u322(pad, 8), op.aux - 1, 8);
          if (row && u322(row) === op.operand) fields.push(["\u5B9F\u884C\u76F4\u524D\u306E\u5909\u6570\u306E\u5024", valueText(view2, u322(row, 4))]);
        }
      }
      const av = view2.record("V32", u322(ctx, 4))?.bytes;
      const v = av && view2.record("VC", u322(av, 8))?.bytes;
      if (v) {
        if (name === "MARK") fields.push(["\u8A18\u9332\u3059\u308B\u30B9\u30BF\u30C3\u30AF\u4F4D\u7F6E", u322(v) + "\uFF08\u73FE\u5728\u306E\u5024\u306E\u500B\u6570\uFF09"]);
        const range = stackRange(view2, op, ctx, u322(v));
        if (range) {
          const { count, start } = range, items = view2.vector(u322(av, 8), start);
          if (items?.width === 4) {
            const first = start - Math.min(start, items.length - items.rows.length);
            for (let i = 0; i < Math.min(count, limit); i++) inputs.push([stackLabel(name, i, count), valueText(view2, u322(Uint8Array.from(items.rows[first + i])))]);
            if (count > limit) inputs.push(["\u307B\u304B", count - limit + " \u500B"]);
            if (!count) inputs.push(["\u5F15\u6570", "\u306A\u3057"]);
          }
        }
      }
    }
  }
  return { fields, expressions, inputs, active };
}

// web/deck-tree-sampler.mjs
function treeSampler(session2, include = () => true) {
  const published = /* @__PURE__ */ new Set();
  return (unitId) => {
    const { machine, image } = session2;
    if (!unitId || published.has(unitId)) return null;
    const limits = { maxRows: 1024, maxBytes: 4 * 1024 * 1024 };
    const selection = machine.phase === 1 ? { followOp: true } : { unitId };
    const { ops, selectedUnit, latestCompiledOp } = observeBank(machine, image, { ...selection, treeOnly: true, ...limits });
    if (!ops.length) return null;
    const complete = machine.phase >= 2 && !!selectedUnit.root;
    if (complete) published.add(unitId);
    const view2 = createDisplayReader(machine.memory, image.kernel.symbols, limits);
    const latest = latestCompiledOp && include(latestCompiledOp) ? latestCompiledOp.id : null;
    return { ...selectedUnit, complete, latest, ops: ops.filter((op) => op.kind && include(op)).map((op) => ({
      ...op,
      preview: complete ? staticOperand(view2, op, unitId) : null
    })) };
  };
}

// web/worker.mjs
var metadata;
var imageText;
var session = null;
var job = 0;
var turnToken = 0;
var lastUpdate = 0;
var view = {};
var deck = false;
var sampleTree;
var lineStart = 0;
var decode = (bytes) => new TextDecoder().decode(Uint8Array.from(bytes));
var turns = new MessageChannel();
var cancel = () => {
  turnToken++;
};
var schedule = () => turns.port2.postMessage(++turnToken);
turns.port1.onmessage = ({ data }) => {
  if (data === turnToken) pump();
};
var send = (type, extra = {}) => postMessage({ type, job, ...extra });
function snapshot() {
  const machine = session.machine;
  const cpu = deck && machine.cpu.getState();
  const result = deck ? {
    status: session.status,
    pauseReason: session.pauseReason,
    phase: machine.phase,
    traceCount: machine.traceCount,
    registers: cpu.registers,
    tstates: cpu.tstates,
    bankWrites: machine.bankWrites,
    line: decode(machine.stdout.slice(lineStart)),
    stderr: session.status === "running" || session.status === "paused" ? "" : decode(machine.stderr),
    fault: machine.fault,
    ...observeBank(machine, session.image, { activeOnly: true })
  } : session.observe({ ...view, followOp: view.unitId == null });
  if (sampleTree) result.tree = sampleTree(result.selectedUnit?.id);
  if (deck && result.pauseReason === "stdout-line") lineStart = machine.stdout.length;
  if (session.status === "paused" && ["stdout-line", "op-or-stdout"].includes(session.mode)) {
    const { pins, memory } = session.machine, { pc, a, c } = result.registers;
    if (pins.iorq && pins.wr && pins.dataOut !== null) {
      const port = pins.addr & 255;
      const prefix = memory.read(pc - 2 & 65535), second = memory.read(pc - 1 & 65535);
      let instruction = null;
      if (a === pins.dataOut && prefix === 237 && second === 121 && c === port) instruction = "OUT (C),A";
      if (a === pins.dataOut && prefix === 211 && second === port) instruction = "OUT (" + port.toString(16).toUpperCase() + "h),A";
      result.cpuWrite = { port, byte: pins.dataOut, instruction };
    }
    if (result.pauseReason === "op" && result.activeOp) {
      try {
        result.opDetail = inspectOp(session, result.activeOp, result.tstates);
      } catch {
        result.opDetail = null;
      }
    }
  }
  send("snapshot", { result });
  lastUpdate = performance.now();
}
function pump() {
  if (session?.status !== "running") return;
  const started = performance.now();
  for (let slices = 0; slices < 4 && session.status === "running"; slices++) {
    session.advance();
    if (performance.now() - started >= 16) break;
  }
  if (session.status !== "running" || performance.now() - lastUpdate >= (deck ? 90 : 200)) snapshot();
  if (session.status === "running") schedule();
}
onmessage = async ({ data }) => {
  const ticket = data.job;
  try {
    if (data.type === "init") {
      const [meta, image] = await Promise.all([fetch("./runtime.json"), fetch("./image.json")]);
      if (!meta.ok || !image.ok) throw Error("Build metadata/image could not be loaded");
      metadata = await meta.json();
      imageText = await image.text();
      await ExecutionSession.create(metadata, imageText, [{ name: "case.pl", bytes: new Uint8Array() }]);
      send("ready", data.deck ? {} : { metadata });
      return;
    }
    if (!metadata || !imageText) throw Error("Runtime is not ready");
    if (data.type === "new" || data.type === "restore") {
      cancel();
      job = data.job;
      session = null;
      view = {};
      deck = data.deck === true;
      lineStart = 0;
      const created = data.type === "restore" ? await ExecutionSession.restore(metadata, imageText, data.saved) : await ExecutionSession.create(metadata, imageText, data.sources, { maxTstates: data.maxTstates, ramPages: data.ramPages, storageBytes: data.storageBytes, storageReadOnly: data.storageReadOnly, stdinBytes: data.stdinBytes });
      if (job !== ticket) return;
      session = created;
      sampleTree = data.withTree ? treeSampler(session) : null;
      if (deck && data.type === "restore") lineStart = session.machine.stdout.length;
      if (data.type === "restore") send("restored", { sources: session.inputs.map((i) => ({ name: i.name, kind: i.kind, bytes: i.bytes })), ramPages: session.options.ramPages, maxTstates: session.options.maxTstates, storageBytes: session.machine.storage.bytes.slice(), storageReadOnly: session.machine.storage.readOnly, stdinBytes: session.machine.stdin.bytes.slice() });
      else session.start(data.mode);
      snapshot();
      schedule();
      return;
    }
    if (data.job !== job || !session) return;
    if (data.type === "inspect-op") {
      let detail = null;
      try {
        detail = inspectOp(session, data.op, data.tstates);
      } catch {
      }
      send("op-detail", { ticket: data.ticket, detail });
    } else if (data.type === "resume") {
      cancel();
      view = { ...view, unitId: null, ...data.view };
      session.start(data.mode);
      if (!deck) snapshot();
      schedule();
    } else if (data.type === "pause") {
      cancel();
      session.pause();
      snapshot();
    } else if (data.type === "stop") {
      cancel();
      session.stop();
      snapshot();
    } else if (data.type === "reset") {
      cancel();
      session.reset();
      view = {};
      snapshot();
    } else if (data.type === "view") {
      view = data.view ?? {};
      snapshot();
    } else if (data.type === "save") {
      const saved = await session.save();
      if (job === ticket) send("saved", { saved });
    } else if (data.type === "storage-export") {
      if (session.status === "running") throw Error("Pause before exporting storage");
      send("storage-exported", { bytes: session.machine.storage.bytes.slice() });
    }
  } catch (error) {
    cancel();
    session?.pause();
    if (ticket === void 0 || ticket === job) send("error", { message: String(error.message ?? error), status: session?.status ?? "error" });
  }
};
//# sourceMappingURL=worker.js.map
