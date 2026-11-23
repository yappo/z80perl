import {opName} from './op-name.mjs';
import {opTreeRows} from './op-tree.mjs';
import {explainOp} from './op-guide.mjs';
import {historyState, pinNames} from './deck-cpu-trace.mjs';

const element = id => document.getElementById(id);
const hex = (value, digits) => value.toString(16).toUpperCase().padStart(digits,'0');

function mountRegisters(host = element('cpu-registers'), names = ['PC', 'SP', 'AF', 'BC', 'DE', 'HL', 'IX', 'IY'], suffix = '') {
  const registers = names.map(name => {
    const pair = document.createElement('div');
    const label = document.createElement('dt');
    const value = document.createElement('dd');
    label.textContent = name + suffix;
    pair.append(label, value);
    host.append(pair);
    return {name, value};
  });
  let previous;
  return (r, changes = 0) => {
    if (previous === r) return;
    previous = r;
    for (const [index,{name,value}] of registers.entries()) {
      const key = name.toLowerCase();
      const word = r && (r[key] ?? ((r[key[0]] << 8) | r[key[1]]));
      const display = r ? hex(word,4) : '—';
      value.classList.toggle('changed', !!r && (!!(changes & (1 << index)) || value.textContent !== display));
      if (value.textContent !== display) value.textContent = display;
    }
  };
}

function mountBus(name, width) {
  const host = element(name+'-bits');
  const output = element(name+'-hex');
  const bits = [];
  for (let bit = width - 1; bit >= 0; bit--) {
    if (bit % 4 === 3) host.append(document.createElement('span'));
    const digit = document.createElement('i');
    digit.title = (name === 'address' ? 'A' : 'D') + bit;
    host.lastElementChild.append(digit);
    bits.push(digit);
  }
  return value => {
    output.textContent = value == null ? '—' : '0x' + hex(value,width / 4);
    bits.forEach((digit,i) => {
      const on = Boolean(value & (1 << (width - i - 1)));
      digit.classList.toggle('on',on);
      digit.textContent = value == null ? '·' : on ? '1' : '0';
    });
  };
}

function mountSignals(host, names) {
  const lights = names.map(name => {
    const light = document.createElement('span');
    light.textContent = name;
    host.append(light);
    return light;
  });
  return isOn => lights.forEach((light,i) => {
    const active = isOn(names[i],i);
    light.classList.toggle('on',active);
    light.title = names[i] + (active ? ' ON' : ' OFF');
  });
}

export function mountMonitor() {
  const registers = mountRegisters();
  const phases = ['起動中', '解析中', '解析完了', '実行中', '終了処理'];
  return (program, result) => {
    element('monitor-program').textContent = program;
    const op = result?.activeOp;
    const operation = result?.status === 'normal' ? '終了' : op ? opName(op) : phases[result?.phase] ?? '—';
    element('vm-op').textContent = result?.waitingForKey ? '—' : operation;
    registers(result?.registers);
  };
}

export function mountProjectionCpu(requestHistory) {
  const registers = mountRegisters();
  const shadow = mountRegisters(element('cpu-shadow'),['AF','BC','DE','HL'],'′');
  const addressBus = mountBus('address',16);
  const dataBus = mountBus('data',8);
  const flags = mountSignals(element('cpu-flags'),['S','Z','Y','H','X','P/V','N','C']);
  const pins = mountSignals(element('cpu-pins'),pinNames);
  const panel = element('cpu-history'), cursor = element('cpu-cursor');
  let latest, saved;
  function paint(cpu) {
    registers(cpu?.registers, cpu?.changes);
    shadow(cpu?.shadowRegisters, (cpu?.changes ?? 0) >> 8);
    addressBus(cpu?.bus?.pins.addr);
    dataBus(cpu?.bus?.data);
    flags((_,i) => Boolean(cpu?.registers.f & (0x80 >> i)));
    pins(name => Boolean(cpu?.bus?.pins[name.toLowerCase()]));
    element('cpu-count').textContent = cpu?.count ? cpu.count.toLocaleString('ja-JP') : '';
  }
  cursor.oninput = () => {
    if (!saved) return;
    const state = historyState(saved, cursor.valueAsNumber);
    paint(state);
    element('cpu-instruction').textContent = 'PC ' + hex(state.startPc,4) + ' → ' + hex(state.registers.pc,4);
  };
  panel.ontoggle = () => {
    saved = null;
    cursor.disabled = true;
    element('cpu-instruction').textContent = '';
    if (panel.open) requestHistory();
    else paint(latest);
  };
  return {
    live(cpu) {
      latest = cpu;
      if (!cpu) { saved = null; panel.open = false; }
      if (!saved) paint(cpu);
    },
    history(data) {
      if (!panel.open || !data.length) return;
      saved = data;
      cursor.max = String(data.length - 1);
      cursor.value = cursor.max;
      cursor.disabled = false;
      cursor.oninput();
    }
  };
}

export function mountProjectionMonitor() {
  const host = element('monitor-tree');
  const detail = element('monitor-detail');
  let tree, current, pinned, previews;
  const rows = new Map();
  host.addEventListener('focusin', event => {
    if (!event.target.matches('button')) return;
    host.querySelector('[tabindex="0"]')?.setAttribute('tabindex','-1');
    event.target.tabIndex = 0;
  });
  host.addEventListener('keydown', event => {
    if (!['ArrowDown','ArrowUp','Home','End'].includes(event.key)) return;
    event.preventDefault();
    const button = event.target;
    const next = {ArrowDown:button.nextElementSibling, ArrowUp:button.previousElementSibling,
      Home:host.firstElementChild, End:host.lastElementChild}[event.key];
    next?.focus();
  });
  host.addEventListener('click', event => {
    const button = event.target.closest('button');
    if (!button) return;
    pinned?.removeAttribute('aria-expanded');
    pinned = pinned === button ? null : button;
    if (pinned) {
      pinned.setAttribute('aria-expanded','true');
      detail.textContent = pinned.title;
    }
    detail.hidden = !pinned;
  });

  return (vm, cpuProgram) => {
    element('cpu-program').textContent = cpuProgram;
    element('monitor-program').textContent = vm.program;
    element('tree-state').textContent = vm.state;
    if (tree !== vm.tree || previews !== Boolean(vm.program)) {
      tree = vm.tree;
      previews = Boolean(vm.program);
      rows.clear();
      current = pinned = null;
      detail.hidden = true;
      const fragment = document.createDocumentFragment();
      for (const {o,depth} of opTreeRows(tree?.ops ?? [],tree?.root)) {
        const button = document.createElement('button');
        button.type = 'button';
        button.className = 'tree-op';
        button.tabIndex = rows.size ? -1 : 0;
        button.style.setProperty('--depth',depth);
        if (depth) button.classList.add('branch');
        const name = opName(o);
        button.title = explainOp(name,o.flags);
        const label = document.createElement('strong');
        label.textContent = name;
        button.append(label);
        if (previews && o.preview) {
          const operand = document.createElement('span');
          operand.className = 'operand';
          operand.textContent = o.preview;
          button.append(operand);
        }
        fragment.append(button);
        rows.set(o.id,button);
      }
      host.replaceChildren(fragment);
      host.scrollTop = 0;
    }
    const row = rows.get(vm.focus);
    if (current !== row) {
      current?.classList.remove('tracked');
      current = row;
      if (row) {
        row.classList.add('tracked');
        if (!pinned && !host.contains(document.activeElement)) {
          host.querySelector('[tabindex="0"]')?.setAttribute('tabindex','-1');
          row.tabIndex = 0;
          const y = row.offsetTop, bottom = y + row.offsetHeight;
          if (y < host.scrollTop || bottom > host.scrollTop + host.clientHeight)
            host.scrollTop = y - (host.clientHeight - row.offsetHeight) / 2;
        }
      }
    }
  };
}
