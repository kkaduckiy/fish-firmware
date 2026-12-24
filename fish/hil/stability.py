"""AT-004: use native 100 ms statistics, not HTTP samples as acceptance evidence."""
import csv
import json
import time


def check_stats(s, final=False):
    if s['UnavailablePolls'] != 0 or s['MaxAgeMs'] >= 2000:
        raise RuntimeError('Unavailable or stale native measurement')
    if final and (s['Phase'] != 2 or s['Count'] < 2):
        raise RuntimeError('Native statistics incomplete')


def run_stability(read, baseline, out, safety, weight, clock=time.monotonic, sleep=time.sleep):
    initial = read('Sensor34 98')['FishHxStats']
    if initial['Phase'] not in (0, 2, 3):
        raise RuntimeError('Existing statistics active')
    owned = False
    try:
        start = read('Sensor34 101')['FishHxStats']
        if start['Phase'] != 1:
            raise RuntimeError('Statistics start rejected')
        owned = True
        began = clock()
        uptime = baseline['Status 11']['StatusSTS']['UptimeSec']
        count = 0
        with (out / 'stability.csv').open('w', newline='', encoding='utf-8') as f:
            writer = csv.writer(f)
            writer.writerow(['elapsed_s','phase','count','weight_g','age_ms','heap_bytes','native_min_heap','uptime_s'])
            while clock() - began < 1860:
                s = read('Sensor34 98')['FishHxStats']
                safety(read)
                w = read('Sensor34 96')['FishWeightSnapshot']
                heap = read('FishMemory')['FishMemory']['HeapBytes']
                u = read('Status 11')['StatusSTS']['UptimeSec']
                writer.writerow([round(clock()-began,3),s['Phase'],s['Count'],w['WeightGrams'],w['AgeMs'],heap,s['MinHeapBytes'],u]); f.flush()
                check_stats(s)
                if u < uptime or s['Count'] < count or w['Available'] != 1 or w['AgeMs'] >= 2000:
                    raise RuntimeError('Reboot, counter reset or stale snapshot')
                uptime, count = u, s['Count']
                if s['Phase'] == 2:
                    owned = False
                    check_stats(s, True)
                    if clock()-began < 1790:
                        raise RuntimeError('Premature completion')
                    if read('Sensor34 3') != baseline['Sensor34 3']:
                        raise RuntimeError('Calibration changed')
                    weight(read)
                    (out/'stability-summary.json').write_text(json.dumps(s, indent=2), encoding='utf-8')
                    return
                if s['Phase'] != 1:
                    raise RuntimeError('Unexpected statistics phase')
                print(f"Stability {clock()-began:.0f}/1800 s; samples={count}", flush=True)
                sleep(5)
        raise RuntimeError('Statistics timeout')
    finally:
        if owned:
            try:
                if read('Sensor34 99')['FishHxStats']['Phase'] not in (2,3):
                    raise RuntimeError('Stop not confirmed')
            except Exception:
                print('Statistics stop not confirmed; inspect device manually', flush=True)
