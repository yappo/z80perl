#!/usr/bin/env python3
"""Check fixed expected numbers mathematically; not a source interpreter."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def calculate(operation, values):
    if operation == 'div':
        a, b = values
        if not b:
            raise ZeroDivisionError
        value = (abs(a) // abs(b)) * (-1 if (a < 0) != (b < 0) else 1)
    elif operation == 'add':
        value = values[0] + values[1]
    elif operation == 'sub':
        value = values[0] - values[1]
    elif operation == 'mul':
        value = values[0] * values[1]
    elif operation == 'neg':
        value = -values[0]
    elif operation == 'literal':
        value = values[0]
    else:
        raise ValueError(operation)
    return (value + 32768) % 65536 - 32768


def main():
    cases = json.loads((ROOT / 'tests/m0/integer-vectors.json').read_text())
    results = []
    for case in cases:
        trace = []
        if case['operation'] == 'sequence':
            actual = None
            for operation, *values in case['operands']:
                actual = calculate(operation, [actual if v == 'previous' else v for v in values])
                trace.append(actual)
        else:
            actual = calculate(case['operation'], case['operands'])
            trace.append(actual)
        results.append({'id': case['id'], 'actual': actual, 'trace': trace,
                        'passed': actual == case['expected']})
    output = ROOT / 'build/m0/integer-results.json'
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps({'scope': 'mathematical expectation checks only; Z80 pending',
                                 'cases': results}, indent=2) + '\n')
    assert all(r['passed'] for r in results), results
    print(f'{len(results)} fixed arithmetic expectations checked; Z80 not executed')


if __name__ == '__main__':
    main()
