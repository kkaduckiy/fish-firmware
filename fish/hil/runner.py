import argparse
import ipaddress
from evidence import device_lock, finish, NoRedirect
import json
import time
import urllib.request
import urllib.parse
import urllib.error
from pathlib import Path
from datetime import datetime, timezone

READ = {'FishVersion','FishStatus','FishMemory','FishSafetyStatus','Sensor34 3','Sensor34 90','Sensor34 96','Sensor34 102','Sensor34 104','Status 10','Status 11','Power1','Power2'}

class Client:
    def __init__(self, host, password):
        self.host = str(ipaddress.IPv4Address(host))
        self.password = password
        self.opener = urllib.request.build_opener(urllib.request.ProxyHandler({}), NoRedirect())
    def command(self, cmd, auth=True):
        if cmd not in READ | {'Sensor34 103','Sensor34 105','Sensor34 98','Sensor34 99','Sensor34 101','Sensor34 107','Sensor34 91','FishTestStart','FishRegressionStart','FishEmergencyStop','FishRegressionStatus','FishRegressionStop'}:
            raise ValueError('Command not allowed')
        params = {'cmnd':cmd}
        if auth:
            params.update(user='admin', password=self.password)
        try:
            with self.opener.open('http://' + self.host + '/cm?' + urllib.parse.urlencode(params), timeout=10) as r:
                return json.load(r)
        except urllib.error.HTTPError as e:
            raise RuntimeError(f'HTTP {e.code}: {cmd}') from None
        except Exception:
            raise RuntimeError(f'Transport or JSON failure: {cmd}') from None

def require(condition, message):
    if not condition:
        raise RuntimeError(message)

def safety(read):
    s = read('FishSafetyStatus')['FishSafetyStatus']
    require(s['StopLatched'] is True and s['PhysicalActuation'] is False, 'Safety interlock')
    require(read('Power1')['POWER1']=='OFF' and read('Power2')['POWER2']=='ON', 'Relay state')

def weight(read, expected_grams=350):
    w=read('Sensor34 102')['FishWeightValidation']
    require(w['Available']==w['Valid']==w['Stable']==1 and w['StableSamples']==3 and abs(w['WeightGrams']-expected_grams)<=2 and w['SpanGrams']<=2, f'Weight baseline: expected {expected_grams} +/- 2 g; actual {w}')

def resolve_weight(mode, expected=None):
    if expected is not None:
        if mode not in ('smoke','calibration','power-cycle'):
            raise ValueError('Weight override not supported for mode')
        return expected
    return 0 if mode in ('calibration','power-cycle','soak') else 350

def run(client, mode, read, interval=5, timeout=4200, out=None, max_drop=None, expected=None):
    try:
        client.command('FishVersion', auth=False)
    except RuntimeError as e:
        require(str(e)=='HTTP 401: FishVersion','Expected HTTP 401')
    else:
        raise RuntimeError('Unauthenticated access accepted')
    if mode=='network-baseline':
        require(read('FishVersion')['FishVersion'] in ('0.4.0','0.5.0'),'Unsupported version')
        from network_baseline import run_network
        return run_network(read, out, safety)
    baseline={c:read(c) for c in sorted(READ)}
    require(baseline['FishVersion']['FishVersion'] in ('0.4.0','0.5.0'),'Unsupported version')
    expected = resolve_weight(mode, expected)
    safety(read); weight(read, expected_grams=expected)
    initial=baseline['Sensor34 104']['FishWeightRegression']
    require(initial['Phase'] in (0,4,5,6),'Existing regression active')
    if mode=='smoke': return
    if mode=='restart-during-running':
        from restart_recovery import run_restart
        return run_restart(read, baseline, out, safety, weight)
    if mode=='virtual-hil':
        from virtual_hil import run_virtual
        return run_virtual(read, baseline, out, safety, weight)
    if mode=='lifecycle-guards':
        from lifecycle import run_guards
        return run_guards(read, out, safety)
    if mode=='calibration':
        from calibration import checkpoint
        return checkpoint(read, baseline, out, safety, weight, expected)
    if mode=='power-cycle':
        from power_cycle import run_power_cycle
        return run_power_cycle(read, baseline, out, safety, weight, expected)
    if mode=='fault-recovery':
        from fault_recovery import run_fault
        return run_fault(read, baseline, out, safety, weight)
    if mode=='soak':
        from soak import run_soak
        return run_soak(read, baseline, out, safety, weight, max_drop=max_drop)
    if mode=='stability':
        from stability import run_stability
        return run_stability(read, baseline, out, safety, weight)
    owned=False
    try:
        owned=True
        read('Sensor34 103')
        deadline=time.monotonic()+timeout
        last=0
        last_uptime=baseline['Status 11']['StatusSTS']['UptimeSec']
        while time.monotonic()<deadline:
            r=read('Sensor34 104')['FishWeightRegression']
            require(r['ValidationMode']==1 and r['Target']==100 and r['Error']==0,'Regression error or mode mismatch')
            require(last<=r['Completed']<=100,'Cycle counter invalid')
            last=r['Completed']
            safety(read)
            read('Sensor34 102'); read('Sensor34 90'); read('FishMemory')
            status=read('Status 11')['StatusSTS']
            require(status['UptimeSec']>=last_uptime,'Possible reboot')
            last_uptime=status['UptimeSec']
            print(f"{last}/100 phase={r['Phase']}",flush=True)
            if r['Phase']==4:
                owned=False
                require(last==100 and r['MaxStableRecoveryMs']<=15000,'Acceptance failure')
                weight(read)
                require(read('Sensor34 3')==baseline['Sensor34 3'],'Calibration changed')
                return
            require(r['Phase'] in (1,2,3),'Unexpected regression phase')
            time.sleep(interval)
        raise RuntimeError('Regression timeout')
    finally:
        if owned:
            try: read('Sensor34 105')
            except Exception: print('Cancellation not confirmed; inspect device manually',flush=True)

def load_password(path):
    # Literal KEY=value format; no interpolation or shell execution.
    values = {}
    for line in path.read_text(encoding='utf-8-sig').splitlines():
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        key, sep, value = line.partition('=')
        if not sep or key.strip() != 'FISH_DEVICE_PASSWORD' or key.strip() in values:
            raise ValueError('Invalid .env configuration')
        values[key.strip()] = value
    password = values.get('FISH_DEVICE_PASSWORD', '')
    if not password.strip() or password == 'CHANGE_ME':
        raise ValueError('Configure FISH_DEVICE_PASSWORD in .env')
    return password


def main():
    p=argparse.ArgumentParser(); p.add_argument('mode',choices=['smoke','regression','stability','soak','calibration','fault-recovery','power-cycle','lifecycle-guards','virtual-hil','restart-during-running','network-baseline']); p.add_argument('--stress',action='store_true'); p.add_argument('--build',type=Path); p.add_argument('--host',default='192.168.10.191'); p.add_argument('--confirm-disconnected',action='store_true'); p.add_argument('--max-drop-bytes',type=int); p.add_argument('--expected-grams',type=int,choices=[0,350],default=None); a=p.parse_args()
    if a.mode=='network-baseline' and a.build is None: p.error('Network baseline requires --build')
    if a.expected_grams is not None and a.mode not in ('smoke','calibration','power-cycle'): p.error('Weight override not supported for mode')
    if a.mode in ('lifecycle-guards','virtual-hil','restart-during-running') and a.build is None: p.error('Lifecycle guards require --build')
    if a.max_drop_bytes is not None and (a.mode!='soak' or a.max_drop_bytes<0): p.error('Invalid soak threshold')
    if a.mode in ('regression','stability','soak','calibration','fault-recovery','power-cycle','lifecycle-guards','virtual-hil','restart-during-running') and not a.confirm_disconnected: p.error('Disconnect motor and confirm with --confirm-disconnected')
    if a.mode in ('fault-recovery','power-cycle') and a.build is None: p.error('Fault recovery requires --build')
    if a.mode=='soak' and (a.max_drop_bytes is None or a.build is None): p.error('Soak requires agreed --max-drop-bytes and --build')
    try:
        password=load_password(Path(__file__).resolve().parent / '.env')
    except (OSError, ValueError):
        p.error('Create fish/hil/.env with FISH_DEVICE_PASSWORD; see .env.example')
    try:
        build_hash=__import__("hashlib").sha256(a.build.read_bytes()).hexdigest() if a.build else None
    except OSError:
        p.error("Build file not readable")
    c=Client(a.host,password)
    out=Path(__file__).parent/'artifacts'/datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'); out.mkdir(parents=True)
    def read(cmd):
        try:
            data=c.command(cmd)
        except Exception:
            with (out/'events.jsonl').open('a',encoding='utf-8') as f: f.write(json.dumps({'time':datetime.now(timezone.utc).isoformat(),'command':cmd,'error':'request failed'})+'\n')
            raise
        logged=data
        if a.mode=='network-baseline' and cmd=='Status 11':
            from network_baseline import project_status
            logged=project_status(data)
        with (out/'events.jsonl').open('a',encoding='utf-8') as f: f.write(json.dumps({'time':datetime.now(timezone.utc).isoformat(),'command':cmd,'response':logged})+'\n')
        return data
    result='PASS'; error=''
    started=time.monotonic()
    try:
        with device_lock(c.host):
            run(c,a.mode,read,interval=0.25 if a.stress else 5, out=out, max_drop=a.max_drop_bytes, expected=a.expected_grams)
    except KeyboardInterrupt: result='CANCELLED'
    except Exception as e: result='FAIL'; error=type(e).__name__ + ': ' + str(e).replace(password,'[REDACTED]')
    finish(out, result, error, a.mode, build_hash, time.monotonic()-started, a.stress)
    print(result,error,out)
    return 0 if result=='PASS' else 1

if __name__=='__main__': raise SystemExit(main())
