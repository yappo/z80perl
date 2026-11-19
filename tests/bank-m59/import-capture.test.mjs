import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, metadata, source, run, s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const files = {
  'lib/Instance.pm': String.raw`package Instance;
sub import { my ($class, $slot) = @_; $$slot = bless {contexts => {}}, $class }
sub contexts { $_[0]->{contexts} }
1;`,
  'lib/API.pm': String.raw`package API;
my $instance;
sub before { $instance }
use Instance (\$instance);
my $contexts = $instance->contexts;
sub contexts { $instance->contexts }
sub store {
    my ($value) = @_;
    $contexts->{key} = $value;
    builtin::weaken($contexts->{key});
}
1;`,
  'lib/Context.pm': `package Context;
use API ();
my $contexts = API::contexts();
sub stored { $contexts->{key} }
BEGIN { 1 }
sub release {
    my ($self) = @_;
    die "wrong object" unless $contexts->{key} == $self;
    delete $contexts->{key};
}
1;`,
};

test('M59 imported instance and shared context across module boundaries', async () => {
  const code = `use Context ();
my $x = bless {}, 'Context';
API::store($x);
print API::before()->contexts == API::contexts() ? 1 : 0;
print $x->stored == $x ? 1 : 0;
$x->release;
print defined($x->stored) ? 1 : 0;`;
  const perl = reference('m59-import-context', code, files);
  assert.equal(perl.status, 0, perl.stderr);
  assert.equal(perl.stdout, '110');
  const inputs = [source(code), ...Object.entries(files).map(([name, code]) => ({...source(code, name), kind: 'module'}))];
  const machine = await ExecutionSession.create(metadata, imageText, inputs, {maxTstates: 280000000});
  const result = run(machine);
  assert.equal(result.exitCode, perl.status, result.stderr);
  assert.equal(result.stdout, perl.stdout);
  assert.equal(result.stderr, perl.stderr);
  assert.deepEqual(checkBankOwnership(machine.memory, s, {machineRoots:true}).problems, []);
});
