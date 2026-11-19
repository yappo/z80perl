import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';import{formatMedia}from'../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code,modules]of [
 ['undefined-call','sub f{print "bad"}my$r=\\&f;undef &f;eval{$r->()};print $@;',{}],
 ['named','sub f{print "bad"}undef &f;print defined(&f)?1:0;',{}],
 ['reference','sub f{print "bad"}my$r=\\&f;undef &$r;print defined(&$r)?1:0;',{}],
 ['redefinition','sub f($){$_[0]}my$r=\\&f;undef &f;print defined(&$r)?1:0;*f=sub{8};print $r->();',{}],
 ['active','sub f{eval{undef &f};print $@;}f();',{}],
 ['ancestor','sub f{g()}sub g{eval{undef &f};print $@;}f();',{}],
 ['module-active','sub f{require "Body.pm"}f();',{'lib/Body.pm':'eval{undef &main::f};print $@;1;'}],
 ['launcher','package A;sub AUTOLOAD{require "heavy.pl";goto \\&launcher}package main;print A::actual();',{'lib/heavy.pl':'package A;sub actual{print "X";42}sub launcher{undef &AUTOLOAD;goto \\&$A::AUTOLOAD}1;'}],
 ['tied-launcher','package A;sub TIEHASH{bless {},$_[0]}sub FETCH{$_[0]->actual($_[1])}sub AUTOLOAD{require "heavy.pl";goto \\&launcher}package main;my%h;tie %h,"A";print $h{x};',{'lib/heavy.pl':'package A;sub actual{print "X";42}sub launcher{undef &AUTOLOAD;goto \\&$A::AUTOLOAD}1;'}],
 ])test('M59 undef CODE '+name,async()=>{
 const p=reference('m59-undef-'+name,code,modules),a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia(Object.entries(modules).map(([name,bytes])=>({name,bytes:Buffer.from(bytes)}))),maxTstates:180000000});const r=run(a);
 assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
