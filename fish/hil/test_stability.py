import pytest
from stability import check_stats, run_stability

@pytest.mark.parametrize('bad', [{'UnavailablePolls':1},{'MaxAgeMs':2000},{'Count':0},{'Phase':3}])
def test_native_reject(bad):
    s=dict(UnavailablePolls=0,MaxAgeMs=1999,Count=1800,Phase=2); s.update(bad)
    with pytest.raises(RuntimeError): check_stats(s, True)

@pytest.mark.parametrize('fail', [False, True])
def test_run(tmp_path, fail):
    t=[0]; commands=[]; active=[False]
    def read(c):
        commands.append(c)
        if c=='Sensor34 101': active[0]=True; return {'FishHxStats':{'Phase':1}}
        if c=='Sensor34 99': return {'FishHxStats':{'Phase':3}}
        if c=='Sensor34 98': return {'FishHxStats':dict(Phase=(2 if t[0]>=1800 else 1) if active[0] else 0, Count=int(t[0])+1,UnavailablePolls=int(fail and active[0]),MaxAgeMs=100,MinHeapBytes=12000)}
        if c=='Sensor34 96': return {'FishWeightSnapshot':dict(Available=1,WeightGrams=350,AgeMs=100)}
        if c=='FishMemory': return {'FishMemory':{'HeapBytes':12000}}
        if c=='Status 11': return {'StatusSTS':{'UptimeSec':100+t[0]}}
        if c=='Sensor34 3': return {'Sensor34':{'Ref':350}}
        raise AssertionError(c)
    def run(): run_stability(read, {'Status 11':{'StatusSTS':{'UptimeSec':100}},'Sensor34 3':{'Sensor34':{'Ref':350}}},tmp_path,lambda r:None,lambda r:None,lambda:t[0],lambda n:t.__setitem__(0,t[0]+n))
    if fail:
        with pytest.raises(RuntimeError): run()
        assert 'Sensor34 99' in commands
    else:
        run(); assert t[0]==1800 and (tmp_path/'stability-summary.json').exists(); assert 'Sensor34 99' not in commands
