import test, { after } from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { assembleFile, assembleSource, symbolsOf, runSource, inspectResult } from '../../build/m2/tools.mjs';

const image = assembleFile('runtime/m2.asm'), abi = symbolsOf(image);
const observations = [];
const word = (m, a) => m[a] | (m[a + 1] << 8);
const reference = path.resolve('build/m0/reference/perl-5.44.0');
const env = Object.fromEntries(Object.entries(process.env).filter(([k]) => !k.startsWith('PERL')));
Object.assign(env, { LC_ALL: 'C', LANG: 'C' });
const version = spawnSync(reference + '/perl', ['-I' + reference + '/lib', '-e', 'print $^V'], { env });
assert.equal(version.status, 0, 'Build the pinned reference Perl using the M0 instructions');
assert.equal(version.stdout.toString(), 'v5.44.0');
const comparisonDir = fs.mkdtempSync(path.resolve('build/m2/comparison-'));

function comparePerl(source, expected) {
  fs.writeFileSync(comparisonDir + '/case.pl', source);
  const result = spawnSync(reference + '/perl', ['-I' + reference + '/lib', 'case.pl'], { cwd: comparisonDir, env });
  assert.equal(result.status, 0, result.stderr?.toString());
  assert.equal(result.signal, null);
  assert.deepEqual(result.stdout, Buffer.from(expected));
  assert.deepEqual(result.stderr, Buffer.alloc(0));
  return { version: '5.44.0', status: result.status, stdoutHex: result.stdout.toString('hex'), stderrHex: '' };
}
function execute(name, source, { stdout = '', code = 0, message, line = 1, compare = !code, ...options } = {}) {
  const r = runSource(source, { image, ...options });
  const o = inspectResult(r);
  // Compact evidence for every case. The demo separately saves the complete tree and token stream.
  observations.push({ name, sourceHex: Buffer.from(source).toString('hex'), stdoutHex: r.stdout.toString('hex'),
    stderr: o.stderr, termination: o.termination, exitCode: o.exitCode, fault: o.fault,
    tstates: o.tstates, phases: o.phases, opCount: o.opCount, svCount: o.svCount,
    parserHighWaterBytes: o.parserHighWaterBytes, valueHighWaterBytes: o.valueHighWaterBytes,
    cpuHighWaterBytes: o.cpuHighWaterBytes, traceCount: r.traceCount, probeCount: r.probeCount });
  assert.equal(r.fault, null, name);
  assert.equal(r.termination, code ? 'abnormal' : 'normal', name);
  assert.equal(r.exitCode, code, name);
  assert.deepEqual(r.stdout, Buffer.from(stdout), name);
  assert.equal(r.stderr.toString(), code ? `Z80 ${message} at case.pl line ${line}.\n` : '', name);
  assert.equal(r.state.registers.sp, abi.CPU_STACK_TOP);
  // Bounds are also enforced on every write by runMachine; source must remain original.
  assert.deepEqual(Buffer.from(r.memory.slice(abi.SOURCE_BASE, abi.SOURCE_BASE + Math.min(Buffer.byteLength(source), 4096))), Buffer.from(source).subarray(0, 4096));
  for (const a of [abi.OP_END, abi.SV_BASE - 1, abi.VALUE_END, abi.CPU_STACK_MIN - 1]) assert.equal(r.memory[a], 0xa5);
  if (code) {
    assert.equal(r.traceCount, 0, 'No OP executed after a compile error');
    assert.ok(!r.phases.some(p => p.phase === 2));
  } else {
    assert.equal(word(r.memory, abi.VALUE_SP), abi.VALUE_BASE);
    assert.deepEqual(r.phases.map(p => p.phase), [4, 1, 2, 3]);
  }
  if (compare) observations.at(-1).perl = comparePerl(source, stdout);
  return r;
}

const valid = [
  ['empty', '', ''], ['comment-only', '# print "ignored"\n# EOF', ''],
  ['empty-statements', '; ;\n;;', ''], ['hello', "print 'hello';", 'hello'],
  ['optional-final-semicolon', 'print "hello"', 'hello'],
  ['statements-and-arguments', 'print "A", \'B\'; print "C", "D";', 'ABCD'],
  ['empty-strings', `print '', "", 'a', '';`, 'a'],
  ['second-argument-group', `print 'a', (("b")), ('c');`, 'abc'],
  ['comments-and-crlf', "# start\r\nprint\t'one', # comment\r\n\"two\"; # end", 'onetwo'],
  ['keyword-no-space', `print'print';print"print"`, 'printprint'],
  ['literal-hash', `print '#text', "#more";`, '#text#more'],
  ['single-escapes', String.raw`print 'a\'b\\c\nd\$x\@a';`, "a'b\\c\\nd\\$x\\@a"],
  ['double-escapes', String.raw`print "a\nb\rc\td\\e\"f\$g\@h";`, 'a\nb\rc\td\\e"f$g@h'],
  ['single-dollar-at', `print '$x @list';`, '$x @list'],
  ['literal-controls', "print 'one\ntwo\tthree\rfour';", 'one\ntwo\tthree\rfour'],
  ['comment-after-final-string', `print 'done' # final comment`, 'done'],
  ['trailing-empty-statements', `; print 'ok';;;;`, 'ok'],
];
for (const [name, source, stdout] of valid) test(`Perl comparison: ${name}`, () => execute(name, source, { stdout }));

test('source tokens, tree links, source lines and execution order are independently observable', () => {
  const source = '# heading\nprint "A",\n \'B\';\nprint \'C\'\n';
  const r = execute('tree-and-positions', source, { stdout: 'ABC' }), o = inspectResult(r);
  assert.deepEqual(o.tokens.map(t => [t.kind, t.lexeme, t.line, t.offset]), [
    [abi.TOK_PRINT, 'print', 2, 10], [abi.TOK_STRING, '"A"', 2, 16], [abi.TOK_COMMA, ',', 2, 19],
    [abi.TOK_STRING, "'B'", 3, 22], [abi.TOK_SEMI, ';', 3, 25],
    [abi.TOK_PRINT, 'print', 4, 27], [abi.TOK_STRING, "'C'", 4, 33], [abi.TOK_EOF, '', 5, 37]
  ]);
  assert.deepEqual(o.ops.map(({ id, kind, next, child, sibling, operand, line }) =>
    [id, kind, next, child, sibling, operand, line]), [
    [1, 1, 2, 0, 2, 1, 2], [2, 1, 3, 0, 0, 2, 3], [3, 2, 4, 1, 5, 2, 2],
    [4, 1, 5, 0, 0, 3, 4], [5, 2, 0, 4, 0, 1, 4]
  ]);
  assert.equal(o.entry, 1); assert.equal(o.root, 3);
  assert.deepEqual(o.trace.map(t => t.id), [1, 2, 3, 4, 5]);
  assert.deepEqual(o.svs.map(s => [s.tag, s.bank, ...s.bytes]), [[2, 0, 65], [2, 0, 66], [2, 0, 67]]);
  assert.equal(o.valueHighWaterBytes, 4);
  assert.ok(o.reductions.length > 0);
  const runtime = r.phases.find(p => p.phase === 2).tstates;
  assert.ok(o.tokens.every(t => t.tstates < runtime));
  assert.ok(o.reductions.every(t => t.tstates < runtime));
});

const invalid = [
  ['no-arguments', 'print;', 22, 'syntax error'],
  ['call-parentheses', "print('x');", 22, 'syntax error'],
  ['spaced-call-parentheses', "print ('x');", 22, 'syntax error'],
  ['missing-semicolon', "print 'x' print 'y'", 22, 'syntax error'],
  ['trailing-comma', "print 'x',;", 22, 'syntax error'],
  ['missing-right-paren', "print 'x', ('y';", 22, 'syntax error'],
  ['unmatched-right-paren', "print 'x');", 22, 'syntax error'],
  ['empty-group', "print 'x', ();", 22, 'syntax error'],
  ['unterminated-single', "print 'abc", 21, 'lexical error'],
  ['unterminated-double', 'print "abc', 21, 'lexical error'],
  ['trailing-backslash', "print 'abc\\", 21, 'lexical error'],
  ['unknown-double-escape', String.raw`print "\q";`, 21, 'lexical error'],
  ['scalar-interpolation', 'print "$x";', 23, 'unsupported syntax'],
  ['array-interpolation', 'print "@x";', 23, 'unsupported syntax'],
  ['print-prefix-word', "printf 'x';", 23, 'unsupported syntax'],
  ['print-case', "PRINT 'x';", 23, 'unsupported syntax'],
  ['integer-later-phase', 'print 1;', 23, 'unsupported syntax'],
  ['variable-later-phase', 'print $x;', 23, 'unsupported syntax'],
  ['my-later-phase', 'my $x;', 23, 'unsupported syntax'],
  ['if-later-phase', "if (1) { print 'x'; }", 23, 'unsupported syntax'],
  ['while-later-phase', "while (1) { print 'x'; }", 23, 'unsupported syntax'],
  ['warn-later-phase', "warn 'x';", 23, 'unsupported syntax'],
  ['die-later-phase', "die 'x';", 23, 'unsupported syntax'],
  ['operator-later-phase', "print 'x' + 1;", 23, 'unsupported syntax'],
];
for (const [name, source, code, message] of invalid) test(`compile rejection: ${name}`, () => {
  execute(name, source, { code, message });
  execute(name + '-after-print', "print 'must not run';\n" + source, { code, message, line: 2 });
});

test('ASCII validation includes comments and string contents', () => {
  for (const byte of [0, 1, 8, 11, 12, 31, 127, 128, 255]) {
    for (const [name, head, tail] of [['comment', "print 'x';\n# ", ''], ['string', "print 'x';\nprint '", "';"]]) {
      execute(`invalid-byte-${name}-${byte}`, Buffer.concat([Buffer.from(head), Buffer.from([byte]), Buffer.from(tail)]),
        { code: 21, message: 'lexical error', line: 2 });
    }
  }
  execute('utf8-rejected', "print '日本語';", { code: 21, message: 'lexical error' });
});
test('error lines use LF counting and preserve the opening line of a multiline string', () => {
  execute('line-1234', '\n'.repeat(1233) + 'print;', { code: 22, message: 'syntax error', line: 1234 });
  execute('crlf-error', "# a\r\nprint 'a';\r\nprint;", { code: 22, message: 'syntax error', line: 3 });
  execute('multiline-error', "\nprint 'a\nb", { code: 21, message: 'lexical error', line: 2 });
});
test('4096-byte input fits; 4097 is rejected by Z80 before execution', () => {
  execute('source-4096', "print 'x';#" + ' '.repeat(4085), { stdout: 'x' });
  execute('source-4097', "print 'x';#" + ' '.repeat(4086), { code: 20, message: 'source capacity error' });
});
test('the largest single literal fitting the source buffer prints every byte', () => {
  const text = 'Z'.repeat(4088);
  const r = execute('literal-4088', "print '" + text + "'", { stdout: text });
  assert.equal(inspectResult(r).constantBytes, 4088);
});
test('256 SV slots fit; the 257th does not enter runops', () => {
  const r = execute('sv-256', 'print ' + Array(256).fill("'a'").join(',') + ';', { stdout: 'a'.repeat(256) });
  assert.equal(word(r.memory, abi.IMAGE_SV_COUNT), 256);
  assert.equal(word(r.memory, abi.VALUE_HIGH_WATER) - abi.VALUE_BASE, 512);
  execute('sv-257', 'print ' + Array(257).fill("''").join(',') + ';', { code: 25, message: 'SV capacity error' });
});
test('512 OP slots support 256 statements without retaining value stack entries', () => {
  const r = execute('op-512', "print '';".repeat(256));
  assert.equal(word(r.memory, abi.IMAGE_OP_COUNT), 512);
  assert.equal(r.traceCount, 512);
  assert.equal(inspectResult(r).valueHighWaterBytes, 2);
});
test('deep groups use the parser stack and reject overflow before writing its neighbor', () => {
  const nested = n => "print 'a', " + '('.repeat(n) + "'b'" + ')'.repeat(n) + ';';
  const r = execute('group-197', nested(197), { stdout: 'ab' });
  assert.equal(inspectResult(r).parserHighWaterBytes, 2040);
  const fail = execute('group-198', nested(198), { code: 27, message: 'parser stack capacity error' });
  assert.equal(fail.memory[abi.VALUE_BASE], 0xa5);
  assert.ok(inspectResult(r).cpuHighWaterBytes <= 32);
});
test('constant and OP allocators guard capacities unreachable from ordinary M2 input', () => {
  // Valid source exhausts its input/SV limit first; enter the allocator directly to test its own bound.
  for (const [name, init, call, code, message] of [
    ['constant-guard', 'LD HL,CONST_END\nLD (CONST_PTR),HL\nLD A,88', 'm2_append_byte', 24, 'constant capacity error'],
    ['op-guard', 'LD HL,OP_CAPACITY\nLD (IMAGE_OP_COUNT),HL', 'm2_new_op', 26, 'OP capacity error']
  ]) {
    const probe = assembleSource('INCLUDE "runtime/m2.asm"\nORG 0x4000\nENTRY probe\nprobe: DI\nLD SP,CPU_STACK_TOP\n' +
      'LD HL,1\nLD (ERROR_LINE),HL\n' + init + '\nCALL ' + call + '\nHALT\n');
    const r = runSource('', { image: probe });
    assert.equal(r.fault, null);
    assert.equal(r.termination, 'abnormal');
    assert.equal(r.exitCode, code);
    assert.equal(r.stderr.toString(), `Z80 ${message} at case.pl line 1.\n`);
    assert.equal(r.stdout.length, 0);
    assert.equal(r.memory[name === 'constant-guard' ? abi.CONST_END : abi.OP_END], 0xa5);
    observations.push({ name, kind: 'direct allocator boundary probe, not a source program', code, stderr: r.stderr.toString() });
  }
});
test('M2 uses unchanged M1 machine code for runtime dispatch and print', () => {
  const old = assembleFile('runtime/m1.asm');
  assert.deepEqual(image.binary.slice(abi.BOOT, abi.RUNTIME_END), old.binary.slice(abi.BOOT, abi.RUNTIME_END));
});
test('the reset vector enters the source compiler too', () => {
  execute('reset-vector', "print 'reset';", { stdout: 'reset', image: { ...image, entry: 0 } });
});

after(() => {
  fs.rmSync(comparisonDir, { recursive: true });
  fs.writeFileSync('build/m2/frontend-observations.json', JSON.stringify({
    reference: { version: '5.44.0', file: 'case.pl', locale: 'C', strict: false, warnings: false },
    note: 'Actual Z80 observations. node:test assertions determine pass/fail; helper probes are labelled separately.', observations
  }, null, 2) + '\n');
});
