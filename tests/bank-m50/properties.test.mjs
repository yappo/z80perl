import test from 'node:test';
import {propertyProbe} from '../../tools/m50/probe-property.mjs';
test('M50 Z80 Unicode inversion lists cross ROM pages and restore the data window',()=>{propertyProbe();});
