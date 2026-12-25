"""Diagnostic virtual regression; operator alone may reset the STOP latch."""
import json
import time


def run_virtual(read, baseline, out, safety, weight, prompt=input,
                clock=time.monotonic, sleep=time.sleep):
    def require(ok, message):
        if not ok:
            raise RuntimeError(message)

    def sample(latched):
        s = read('FishSafetyStatus')['FishSafetyStatus']
        require(s['StopLatched'] is latched and s['PhysicalActuation'] is False
                and s['LocalStopMapped'] is True and s['LocalStopBlocked'] is False,
                'Safety state mismatch')
        require(read('Power1')['POWER1'] == 'OFF' and read('Power2')['POWER2'] == 'ON', 'Relay state')
        v = read('FishStatus')['FishStatus']
        require(v['PhysicalActuation'] is False and v['CorePhase'] == 'BLOCKED', 'Core state mismatch')
        return v

    def regression():
        return read('FishRegressionStatus')['FishRegressionStatus']

    def command(cmd, accepted=True):
        require(read(cmd).get(cmd) is accepted, 'Unexpected response: '+cmd)

    safety(read)
    require(regression()['Phase'] in ('IDLE','PASS','FAIL','CANCELLED'), 'Existing virtual regression')
    require(sample(True)['VirtualOn'] is False, 'Existing virtual output')
    report = {}
    try:
        require(prompt('Motor disconnected. In Tasmota console run FishFaultReset, then type READY: ').strip() == 'READY', 'Operator cancelled')
        sample(False)
        command('FishRegressionStart')
        command('FishRegressionStart', False)
        command('FishTestStart', False)
        require(regression()['Phase'] == 'RUNNING', 'Expected running')
        command('FishRegressionStop')
        cancelled = regression()
        require(cancelled['Phase'] == 'CANCELLED' and sample(False)['VirtualOn'] is False, 'Cancellation failed')
        sleep(5)
        require(regression() == cancelled and sample(False)['VirtualOn'] is False, 'Resumed after cancellation')
        report['cancelled'] = cancelled
        command('FishRegressionStart')
        deadline = clock()+720
        last = 0
        uptime = baseline['Status 11']['StatusSTS']['UptimeSec']
        while clock() < deadline:
            r = regression()
            v = sample(False)
            now = read('Status 11')['StatusSTS']['UptimeSec']
            require(now >= uptime, 'Unexpected restart')
            uptime = now
            require(r['Target'] == 100 and last <= r['Completed'] <= 100, 'Invalid counter')
            last = r['Completed']
            require(r['MinHeapBytes'] > 0 and 0 <= r['MaxDurationMs'] <= 5000, 'Invalid regression metrics')
            if r['Phase'] == 'PASS':
                require(last == 100 and 3000 <= r['MaxDurationMs'] <= 5000 and v['VirtualOn'] is False, 'Incomplete regression')
                report['regression'] = r
                break
            require(r['Phase'] == 'RUNNING', 'Unexpected regression phase')
            sleep(1)
        else:
            raise RuntimeError('Virtual regression timeout')
        weight(read)
        require(read('Sensor34 3') == baseline['Sensor34 3'], 'Calibration changed')
    finally:
        command('FishEmergencyStop')
        safety(read)
        require(read('FishStatus')['FishStatus']['VirtualOn'] is False, 'Virtual output remains on')
    report['stop_confirmed'] = True
    (out/'virtual-hil.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
