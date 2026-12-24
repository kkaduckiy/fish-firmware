"""Offline comparison of two successful calibration runs; never contacts device."""
import argparse
import json
import re
from pathlib import Path
from calibration import FIELDS, compare


def load_run(path):
    result = json.loads((path/'result.json').read_text(encoding='utf-8'))
    point = json.loads((path/'calibration-checkpoint.json').read_text(encoding='utf-8'))
    if result['mode'] != 'calibration' or result['result'] != 'PASS' or result['exit_code'] != 0:
        raise ValueError('Checkpoint run did not pass')
    digest = result['build_sha256']
    if not isinstance(digest, str) or not re.fullmatch('[0-9a-f]{64}', digest):
        raise ValueError('Missing build SHA-256')
    if set(point['calibration']) != set(FIELDS) or any(type(v) is not int for v in point['calibration'].values()):
        raise ValueError('Invalid calibration schema')
    if type(point['uptime']) is not int or point['uptime'] < 0 or point['expected_grams'] not in (0,350):
        raise ValueError('Invalid checkpoint metadata')
    return point, digest


def verify(before, after, scenario):
    if before.resolve() == after.resolve():
        raise ValueError('Distinct runs required')
    a, ha = load_run(before)
    b, hb = load_run(after)
    compare(a,b)
    if ha != hb:
        raise ValueError('Build SHA-256 differs')
    if scenario == 'restart':
        if a['expected_grams'] != b['expected_grams'] or b['uptime'] >= a['uptime']:
            raise ValueError('Same load and observed uptime decrease required')
    elif scenario == 'load':
        if {a['expected_grams'],b['expected_grams']} != {0,350} or b['uptime'] < a['uptime']:
            raise ValueError('Distinct loads and nondecreasing uptime required')
    else:
        raise ValueError('Unknown scenario')
    return dict(result='PASS', scenario=scenario, before=str(before), after=str(after),
                calibration=a['calibration'], build_sha256=ha, before_uptime=a['uptime'], after_uptime=b['uptime'],
                limitation='Offline evidence only; restart cause and physical safety not independently verified')


def main():
    import sys
    if len(sys.argv)==3 and sys.argv[1]=='--list':
        for path in sorted(Path(sys.argv[2]).glob('*/calibration-checkpoint.json')):
            try:
                point, digest = load_run(path.parent)
                print(path.parent.name, point['expected_grams'], point['uptime'], point['version'])
            except (OSError, ValueError, KeyError, TypeError) as e:
                print(path.parent.name, 'INVALID:', e)
        return 0
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('before',type=Path); p.add_argument('after',type=Path)
    p.add_argument('--scenario',choices=['load','restart'],required=True)
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args()
    try:
        report=verify(a.before,a.after,a.scenario)
    except (OSError,ValueError,RuntimeError,KeyError,TypeError) as e:
        report=dict(result='FAIL',scenario=a.scenario,error=str(e))
    try:
        with a.output.open('x',encoding='utf-8') as f:
            json.dump(report,f,indent=2)
    except FileExistsError:
        print('Output already exists; choose a unique path:', a.output)
        return 1
    print(report['result'],a.output)
    return int(report['result']!='PASS')

if __name__=='__main__':
    raise SystemExit(main())
