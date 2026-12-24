"""Single bounded diagnostic injection; never changes calibration."""
import json
import time
from calibration import checkpoint, compare


def run_fault(read, baseline, out, safety, weight, clock=time.monotonic, sleep=time.sleep):
    before = checkpoint(read, baseline, out, safety, weight, 350)
    status = read('Sensor34 90')['FishHxStatus']
    if status['Injected'] or not status['Initialized']:
        raise RuntimeError('HX711 not idle')
    start = clock()
    observed = False
    (out/'fault-before.json').write_text(json.dumps(before,indent=2),encoding='utf-8')
    # Native injection expires after 20 seconds even if the host disconnects.
    injected = read('Sensor34 91')['FishHxStatus']
    if injected['Injected'] != 1:
        raise RuntimeError('Injection not confirmed')
    while clock()-start < 60:
        safety(read)
        s = read('Sensor34 90')['FishHxStatus']
        w = read('Sensor34 102')['FishWeightValidation']
        u = read('Status 11')['StatusSTS']['UptimeSec']
        if u < before['uptime'] or u < before['uptime'] + clock()-start-5:
            raise RuntimeError('Possible reboot')
        if s['Injected'] and not w['Available'] and not w['Valid']:
            observed = True
        if not s['Injected'] and s['Initialized'] and w['Available'] and w['Valid'] and w['Stable']:
            if not observed or s['Timeouts'] <= status['Timeouts'] or s['Inits'] <= status['Inits']:
                raise RuntimeError('Fault evidence missing')
            weight(read, expected_grams=350)
            after = checkpoint(read, baseline, out, safety, weight, 350)
            compare(before, after)
            (out/'fault-recovery.json').write_text(json.dumps(dict(before=before,after=after,elapsed_seconds=clock()-start,invalid_observed=observed,initial_status=status,final_status=s),indent=2),encoding='utf-8')
            return
        sleep(1)
    raise RuntimeError('Fault recovery timeout')
