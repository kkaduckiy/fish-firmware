import pytest
from restart_recovery import run_restart

@pytest.mark.parametrize('case',['pass','no_restart','resumed','unsafe','changed','offline','not_running','cancel'])
def test_restart(tmp_path,case):
    s=dict(t=0,boot=False,locked=True,on=False,phase='IDLE')
    def read(cmd):
        if cmd=='Status 11':
            if s['boot'] and case=='offline': raise RuntimeError('Transport or JSON failure: Status 11')
            return {'StatusSTS':{'UptimeSec':int(s['t'])+(0 if s['boot'] and case!='no_restart' else 500)}}
        if cmd=='FishSafetyStatus': return {cmd:dict(StopLatched=s['locked'],PhysicalActuation=False,LocalStopMapped=True,LocalStopBlocked=False)}
        if cmd=='Power1': return {'POWER1':'ON' if s['boot'] and case=='unsafe' else 'OFF'}
        if cmd=='Power2': return {'POWER2':'ON'}
        if cmd=='FishStatus': return {cmd:dict(PhysicalActuation=False,CorePhase='BLOCKED',VirtualOn=s['on'],ExecutionPhase='RUNNING' if s['on'] else 'IDLE')}
        if cmd=='FishRegressionStatus': return {cmd:dict(Phase=s['phase'],Completed=0)}
        if cmd=='FishRegressionStart':
            if s['locked']: return {cmd:False}
            s.update(phase='RUNNING',on=case!='not_running'); return {cmd:True}
        if cmd=='FishTestStart': return {cmd:False}
        if cmd=='FishEmergencyStop': s.update(locked=True,on=False,phase='IDLE'); return {cmd:True}
        if cmd=='FishVersion': return {cmd:'0.4.0'}
        if cmd=='Sensor34 3': return {'Sensor34':{'Ref':351 if s['boot'] and case=='changed' else 350}}
        raise AssertionError(cmd)
    def prompt(msg):
        if 'READY' in msg:
            if case=='cancel': return 'NO'
            s['locked']=False; return 'READY'
        s.update(boot=True,locked=True,on=case=='resumed',phase='RUNNING' if case=='resumed' else 'IDLE'); return 'RESTARTED'
    def sleep(n): s['t']+=n
    baseline={c:read(c) for c in ('FishVersion','Sensor34 3')}
    args=(read,baseline,tmp_path,lambda _:None,lambda _:None)
    kw=dict(prompt=prompt,clock=lambda:s['t'],sleep=sleep)
    if case=='pass':
        run_restart(*args,**kw); assert (tmp_path/'restart-recovery.json').exists()
    else:
        with pytest.raises(RuntimeError): run_restart(*args,**kw)
    assert s['locked'] and not s['on']
