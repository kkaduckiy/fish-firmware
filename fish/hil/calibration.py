"""Read-only calibration checkpoint; no tare, restart or flash writes."""
import json

FIELDS = ('Ref','Cal','Prec','Max','Tare','AbsConvA','AbsConvB')

def checkpoint(read, baseline, out, safety, weight, expected):
    safety(read)
    if read('Sensor34 98')['FishHxStats']['Phase'] not in (0,2,3):
        raise RuntimeError('Statistics active')
    state = read('Sensor34 107')['FishCalibration']
    if state['Phase'] not in (0,4,5,6):
        raise RuntimeError('Calibration active')
    config = baseline['Sensor34 3']['Sensor34']
    if any(type(config[k]) is not int for k in FIELDS):
        raise RuntimeError('Invalid calibration fields')
    if not (0 < config['Ref'] <= config['Max'] and config['Cal'] > 0):
        raise RuntimeError('Invalid calibration bounds')
    weight(read, expected_grams=expected)
    safety(read)
    if read('Sensor34 3') != baseline['Sensor34 3']:
        raise RuntimeError('Calibration changed during checkpoint')
    result = dict(calibration={k:config[k] for k in FIELDS}, expected_grams=expected,
                  uptime=read('Status 11')['StatusSTS']['UptimeSec'], version=baseline['FishVersion']['FishVersion'])
    (out/'calibration-checkpoint.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
    return result

def compare(before, after):
    if before['version'] != after['version'] or before['calibration'] != after['calibration']:
        raise RuntimeError('Calibration or firmware changed between checkpoints')
