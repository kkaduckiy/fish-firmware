import pytest
from lifecycle import run_guards
from runner import resolve_weight, Client

@pytest.mark.parametrize('mode,override,w', [('smoke',None,350),('smoke',0,0),('smoke',350,350),('soak',None,0),('power-cycle',None,0),('calibration',None,0),('regression',None,350),('stability',None,350),('fault-recovery',None,350),('lifecycle-guards',None,350)])
def test_profile(mode,override,w):
    assert resolve_weight(mode,override)==w

def test_override_rejected():
    with pytest.raises(ValueError): resolve_weight('regression',0)

@pytest.mark.parametrize('case',['pass','accepted','busy','unsafe','stop-fail'])
def test_guards(tmp_path,case):
    calls=[]
    def safety(read):
        if case=='unsafe': raise RuntimeError('unsafe')
    def read(cmd):
        calls.append(cmd)
        if cmd=='FishStatus': return {cmd:dict(PhysicalActuation=False,VirtualOn=case=='busy',ExecutionPhase='IDLE')}
        if cmd=='FishRegressionStatus': return {cmd:dict(Phase='IDLE')}
        if cmd=='FishEmergencyStop': return {cmd:case!='stop-fail'}
        return {cmd:case=='accepted'}
    if case=='pass':
        run_guards(read,tmp_path,safety)
        assert (tmp_path/'lifecycle-guards.json').exists()
    else:
        with pytest.raises(RuntimeError): run_guards(read,tmp_path,safety)
        assert not (tmp_path/'lifecycle-guards.json').exists()
    if case in ('busy','unsafe'): assert 'FishTestStart' not in calls
    if case=='accepted': assert 'FishEmergencyStop' in calls

@pytest.mark.parametrize('cmd',['FishFaultReset','Power1 ON','Reset 1','Restart 1'])
def test_no_unlock_or_destructive(cmd):
    with pytest.raises(ValueError): Client('127.0.0.1','secret').command(cmd)
