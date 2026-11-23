// Sample the same pins the machine services at the end of an execution slice.
// Reading an I/O device again here could consume the presenter's next key.
export function sampleCpuBus(machine) {
  const pins = machine.pins;
  let data = 0xff;
  if (pins.wr && (pins.mreq || pins.iorq) && pins.dataOut !== null) data = pins.dataOut;
  else if (pins.rd && pins.mreq) data = machine.memory.read(pins.addr);
  else if (pins.rd && pins.iorq) data = machine.readLatch ?? 0xff;
  return {pins,data};
}
