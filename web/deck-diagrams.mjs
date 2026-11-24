import machine from './perl-computer.svg';
import bus from './perl-computer-bus.svg';
import wiring from './perl-computer-wiring.svg';
import worker from './perl-computer-worker.svg';
import cpuBug from './cpu-bug.svg';
import cpuFix from './cpu-fix.svg';
import parserMemory from './table-position.svg';
import sharedValues from './shared-values.svg';
import tableStorage from './table-storage.svg';

const diagrams = new Map([
  ['machine-diagram', machine],
  ['bus-diagram', bus],
  ['wiring-diagram', wiring],
  ['worker-diagram', worker],
  ['cpu-bug-diagram', cpuBug],
  ['cpu-fix-diagram', cpuFix],
  ['table-position-diagram', parserMemory],
  ['shared-values-diagram', sharedValues],
  ['table-storage-diagram', tableStorage],
]);

export function populateDiagrams(root) {
  for (const figure of root.querySelectorAll('figure[id]')) {
    const svg = diagrams.get(figure.id);
    if (svg) figure.innerHTML = svg;
  }
}
