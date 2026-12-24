"""AT-005 read-only 24-hour observation; trend acceptance is operator-defined."""
import csv
import json
import time
from statistics import median


def run_soak(read, baseline, out, safety, weight, duration=86400, interval=30,
             max_drop=None, clock=time.monotonic, sleep=time.sleep):
    if read('Sensor34 98')['FishHxStats']['Phase'] not in (0, 2, 3):
        raise RuntimeError('Existing statistics active')
    start = clock()
    initial = baseline['Status 11']['StatusSTS']
    uptime = initial['UptimeSec']
    samples = []
    with (out/'soak.csv').open('w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f)
        writer.writerow(['elapsed_s','heap_bytes','uptime_s','mqtt_count','wifi_count'])
        while True:
            safety(read)
            heap = read('FishMemory')['FishMemory']['HeapBytes']
            status = read('Status 11')['StatusSTS']
            elapsed = clock()-start
            u = status['UptimeSec']
            mqtt = status['MqttCount']; wifi = status['Wifi']['LinkCount']
            writer.writerow([round(elapsed,3),heap,u,mqtt,wifi]); f.flush()
            if heap <= 0 or u < uptime or u < initial['UptimeSec'] + elapsed - 10:
                raise RuntimeError('Invalid heap or possible reboot')
            uptime = u
            samples.append((elapsed,heap,mqtt,wifi))
            if elapsed >= duration:
                break
            print(f'Soak {elapsed:.0f}/{duration} s; heap={heap}', flush=True)
            sleep(min(interval, duration-elapsed))
    if read('Sensor34 3') != baseline['Sensor34 3']:
        raise RuntimeError('Calibration changed')
    weight(read, expected_grams=0)
    safety(read)
    n = max(1,len(samples)//10)
    first = median(x[1] for x in samples[:n]); last = median(x[1] for x in samples[-n:])
    drop = first-last
    summary = dict(duration_seconds=samples[-1][0], samples=len(samples),
                   min_heap=min(x[1] for x in samples), max_heap=max(x[1] for x in samples),
                   first_decile_median=first,last_decile_median=last,drop_bytes=drop,
                   mqtt_count_delta=samples[-1][2]-initial['MqttCount'],
                   wifi_count_delta=samples[-1][3]-initial['Wifi']['LinkCount'],
                   max_drop_bytes=max_drop, acceptance='PENDING_THRESHOLD' if max_drop is None else ('PASS' if drop<=max_drop else 'FAIL'))
    (out/'soak-summary.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
    if max_drop is None:
        raise RuntimeError('Observation complete; trend threshold not agreed')
    if drop > max_drop:
        raise RuntimeError('Heap trend exceeds configured threshold')
