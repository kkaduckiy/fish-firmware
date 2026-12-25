"""Read-only power-cycle observation; physical disconnection is operator attested."""
import json
import time
from calibration import checkpoint, compare


def run_power_cycle(read, baseline, out, safety, weight, expected=0,
                    clock=time.monotonic, sleep=time.sleep, prompt=input):
    before = checkpoint(read, baseline, out, safety, weight, expected)
    (out/'power-before.json').write_text(json.dumps(before, indent=2), encoding='utf-8')
    if before['uptime'] < 120:
        raise RuntimeError('Wait until uptime is at least 120 seconds')
    if prompt('Disconnect controller low-voltage power, then type OFF: ').strip() != 'OFF':
        raise RuntimeError('Power-off not attested')
    try:
        read('FishVersion')
    except RuntimeError as e:
        if str(e) != 'Transport or JSON failure: FishVersion':
            raise
    else:
        raise RuntimeError('Controller still responds while power is declared off')
    sleep(5)
    if prompt('Restore controller power, then type ON: ').strip() != 'ON':
        raise RuntimeError('Power-on not attested')
    deadline = clock()+120
    while clock()<deadline:
        try:
            read('FishVersion')
        except RuntimeError as e:
            if str(e) != 'Transport or JSON failure: FishVersion':
                raise
            sleep(2)
            continue
        safety(read)
        w=read('Sensor34 102')['FishWeightValidation']
        if w['Available']==w['Valid']==w['Stable']==1 and w['StableSamples']==3:
            break
        sleep(2)
    else:
        raise RuntimeError('Recovery timeout')
    fresh={c:read(c) for c in baseline}
    safety(read)
    if fresh['Sensor34 104']['FishWeightRegression']['Phase'] not in (0,4,5,6):
        raise RuntimeError('Regression active after restart')
    after=checkpoint(read,fresh,out,safety,weight,expected)
    compare(before,after)
    if after['uptime']>=before['uptime']:
        raise RuntimeError('No uptime decrease')
    report=dict(result='PASS',before=before,after=after,operator_attested=True,
                offline_observed=True,limitation='No independent power or GPIO measurement; transport/JSON failure is not proof of power loss')
    (out/'power-cycle.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
