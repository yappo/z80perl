import test from 'node:test';
import {codecProbe} from '../../tools/m50/probe-codec.mjs';
test('M50 Z80 extended UTF-8 codec matches pinned Perl, validates boundaries and resumes',()=>{codecProbe();});
