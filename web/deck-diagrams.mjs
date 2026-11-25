import machine from './perl-computer.svg';
import bus from './perl-computer-bus.svg';
import wiring from './perl-computer-wiring.svg';
import worker from './perl-computer-worker.svg';
import cpuBug from './cpu-bug.svg';
import cpuFix from './cpu-fix.svg';
import parserMemory from './table-position.svg';
import sharedValues from './shared-values.svg';
import tableStorage from './table-storage.svg';
import stdinPoll from './stdin-poll.svg';
import callDiagram from './call-diagram.svg';
import lexicalDiagram from './lexical-diagram.svg';
import returnDiagram from './return-diagram.svg';
import zpfsOverview from './zpfs-overview-diagram.svg';
import moduleLoad from './module-load-diagram.svg';
import moduleDisk from './module-disk-diagram.svg';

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
  ['call-diagram', callDiagram],
  ['lexical-diagram', lexicalDiagram],
  ['return-diagram', returnDiagram],
  ['zpfs-overview-diagram', zpfsOverview],
  ['module-load-diagram', moduleLoad],
  ['module-disk-diagram', moduleDisk],
  ['stdin-poll-diagram', stdinPoll],
]);

export function populateDiagrams(root) {
  for (const figure of root.querySelectorAll('figure[id]')) {
    const svg = diagrams.get(figure.id);
    if (svg && !figure.querySelector('svg')) figure.insertAdjacentHTML('beforeend',svg);
  }
}
