"""Read-only network observation; counters do not prove a live TLS session."""
import json
import time
from datetime import datetime


def project_status(data):
    s = data['StatusSTS']; w = s['Wifi']
    return {'uptime': s['UptimeSec'], 'mqtt_count': s['MqttCount'],
            'wifi_count': w['LinkCount'], 'rssi': w['RSSI'],
            'signal_dbm': w['Signal'], 'device_time': s['Time']}


def run_network(read, out, safety, sleep=time.sleep):
    samples = []
    try:
        for i in range(3):
            safety(read)
            s = project_status(read('Status 11'))
            s['heap_bytes'] = read('FishMemory')['FishMemory']['HeapBytes']
            samples.append(s)
            for k in ('uptime','mqtt_count','wifi_count','rssi','signal_dbm','heap_bytes'):
                if type(s[k]) is not int:
                    raise RuntimeError('Invalid network metric: '+k)
            if not (s['uptime'] >= 0 and s['mqtt_count'] >= 1 and s['wifi_count'] >= 1
                    and 0 <= s['rssi'] <= 100 and s['heap_bytes'] > 0):
                raise RuntimeError('Invalid network baseline')
            datetime.fromisoformat(s['device_time'])
            if i and (s['uptime'] < samples[i-1]['uptime'] or any(
                    s[k] != samples[0][k] for k in ('mqtt_count','wifi_count'))):
                raise RuntimeError('Restart or connection counter changed')
            if i < 2: sleep(5)
        safety(read)
    finally:
        (out/'network-baseline.json').write_text(json.dumps(dict(samples=samples,
            mqtt_live='NOT_VERIFIED', tls='NOT_VERIFIED', dns='NOT_VERIFIED',
            ntp_sync='NOT_VERIFIED', acl='NOT_VERIFIED'), indent=2), encoding='utf-8')
