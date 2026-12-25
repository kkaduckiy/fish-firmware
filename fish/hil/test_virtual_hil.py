import pytest
from virtual_hil import run_virtual

@pytest.mark.parametrize('case',['pass','reject','unsafe','reboot','cancel','bad_count'])
def test_virtual_hil(tmp_path,case):
    state=dict(latched=True, phase='IDLE', starts=0, count=0, t=0, on=False)
    def read(cmd):
        if cmd=='FishSafetyStatus': return {cmd:dict(StopLatched=state['latched'],PhysicalActuation=False,LocalStopMapped=True,LocalStopBlocked=False)}
        if cmd=='FishStatus': return {cmd:dict(PhysicalActuation=False,CorePhase='BLOCKED',VirtualOn=state['on'])}
        if cmd=='Power1': return {'POWER1':'ON' if case=='unsafe' and not state['latched'] else 'OFF'}
        if cmd=='Power2': return {'POWER2':'ON'}
        if cmd=='FishRegressionStart':
            if state['phase']=='RUNNING': return {cmd:case=='reject'}
            state.update(phase='RUNNING',count=0,on=True,starts=state['starts']+1); return {cmd:True}
        if cmd=='FishTestStart': return {cmd:False}
        if cmd=='FishRegressionStop': state.update(phase='CANCELLED',on=False); return {cmd:True}
        if cmd=='FishEmergencyStop': state.update(latched=True,on=False); return {cmd:True}
        if cmd=='FishRegressionStatus': return {cmd:dict(Phase=state['phase'],Completed=state['count'],Target=100,MinHeapBytes=10000,MaxDurationMs=3000)}
        if cmd=='Status 11': return {'StatusSTS':{'UptimeSec':0 if case=='reboot' else 100}}
        if cmd=='Sensor34 3': return {'Sensor34':{'Ref':350}}
        raise AssertionError(cmd)
    def prompt(_):
        if case=='cancel': return 'NO'
        state['latched']=False; return 'READY'
    def sleep(n):
        state['t']+=n
        if state['starts']==2:
            state.update(phase='PASS',count=99 if case=='bad_count' else 100,on=False)
    baseline={c:read(c) for c in ('Sensor34 3','Status 11')}; baseline['Status 11']['StatusSTS']['UptimeSec']=100
    args=(read,baseline,tmp_path,lambda _:None,lambda _:None)
    kw=dict(prompt=prompt,clock=lambda:state['t'],sleep=sleep)
    if case=='pass':
        run_virtual(*args,**kw); assert (tmp_path/'virtual-hil.json').exists()
    else:
        with pytest.raises(RuntimeError): run_virtual(*args,**kw)
    assert state['latched'] and not state['on']
