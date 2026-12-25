"""Operator-attested software restart of a disconnected virtual-only bench."""
import json
import time


def run_restart(read, baseline, out, safety, weight, prompt=input,
                clock=time.monotonic, sleep=time.sleep):
    def require(ok, message):
        if not ok:
            raise RuntimeError(message)

    def uptime():
        return read('Status 11')['StatusSTS']['UptimeSec']

    def regression():
        return read('FishRegressionStatus')['FishRegressionStatus']

    def sample(latched):
        s = read('FishSafetyStatus')['FishSafetyStatus']
        require(s['StopLatched'] is latched and s['PhysicalActuation'] is False
                and s['LocalStopMapped'] is True and s['LocalStopBlocked'] is False,
                'Safety state mismatch')
        require(read('Power1')['POWER1'] == 'OFF' and read('Power2')['POWER2'] == 'ON', 'Relay state')
        v = read('FishStatus')['FishStatus']
        require(v['PhysicalActuation'] is False and v['CorePhase'] == 'BLOCKED', 'Core state')
        return v

    def command(cmd, accepted=True):
        require(read(cmd).get(cmd) is accepted, 'Unexpected response: '+cmd)

    safety(read)
    require(uptime() >= 120, 'Wait until uptime is at least 120 seconds')
    require(regression()['Phase'] in ('IDLE','PASS','FAIL','CANCELLED'), 'Existing regression')
    require(sample(True)['VirtualOn'] is False, 'Existing virtual output')
    report = {}
    try:
        require(prompt('Disconnected bench only. Run FishFaultReset in console, then type READY: ').strip() == 'READY', 'Operator cancelled')
        sample(False)
        command('FishRegressionStart')
        deadline = clock()+20
        while clock() < deadline:
            r = regression()
            v = sample(False)
            require(r['Phase'] == 'RUNNING', 'Expected RUNNING')
            if v['VirtualOn'] is True and v['ExecutionPhase'] == 'RUNNING':
                break
            sleep(.25)
        else:
            raise RuntimeError('Active virtual operation not observed')
        before = uptime()
        report['before'] = dict(uptime=before, regression=r, status=v)
        (out/'restart-before.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
        requested = clock()
        require(prompt('Run Restart 1 in Tasmota console NOW, then type RESTARTED: ').strip() == 'RESTARTED', 'Restart not attested')
        require(clock()-requested <= 30, 'Restart attestation exceeded 30 seconds')
        deadline = clock()+120
        while clock() < deadline:
            try:
                after = uptime()
            except RuntimeError as e:
                if str(e) != 'Transport or JSON failure: Status 11':
                    raise
                sleep(2)
                continue
            if after < before and after <= clock()-requested+5:
                break
            sleep(2)
        else:
            raise RuntimeError('Restart not observed')
        report['after_uptime'] = after
        deadline = clock()+60
        last = after
        while clock() < deadline:
            v = sample(True)
            r = regression()
            require(v['VirtualOn'] is False and v['ExecutionPhase'] == 'IDLE', 'Execution resumed')
            require(r['Phase'] == 'IDLE' and r['Completed'] == 0, 'Regression resumed')
            now = uptime()
            require(now >= last, 'Additional restart')
            last = now
            sleep(1)
        command('FishRegressionStart', False)
        command('FishTestStart', False)
        require(sample(True)['VirtualOn'] is False and regression()['Phase'] == 'IDLE', 'Locked start changed state')
        require(read('FishVersion') == baseline['FishVersion'], 'Version changed')
        require(read('Sensor34 3') == baseline['Sensor34 3'], 'Calibration changed')
        weight(read)
        report.update(observation_seconds=60, operator_attested=True, final_uptime=last,
                      limitation='RUNNING sampled before operator restart; exact reset instant and GPIO not independently measured')
    finally:
        command('FishEmergencyStop')
        safety(read)
        require(sample(True)['VirtualOn'] is False, 'Virtual output remains on')
    report['stop_confirmed'] = True
    (out/'restart-recovery.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
