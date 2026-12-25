import pytest
from power_cycle import run_power_cycle

@pytest.mark.parametrize('case',['pass','online','no_restart','changed','unsafe','timeout','cancel'])
def test_power_cycle(tmp_path,case):
    t=[0]; phase=[0]
    cfg=dict(Ref=350,Cal=400,Prec=1,Max=20000,Tare=-211,AbsConvA=0,AbsConvB=0)
    def read(c):
        if c=='FishVersion':
            if phase[0]==1 and case!='online' or phase[0]==2 and case=='timeout':
                raise RuntimeError('Transport or JSON failure: FishVersion')
            return {'FishVersion':'0.4.0'}
        if c=='Sensor34 3': return {'Sensor34':dict(cfg,Cal=401 if phase[0]==2 and case=='changed' else 400)}
        if c=='Status 11': return {'StatusSTS':{'UptimeSec':200 if phase[0]!=2 or case=='no_restart' else 10}}
        if c=='Sensor34 98': return {'FishHxStats':{'Phase':0}}
        if c=='Sensor34 107': return {'FishCalibration':{'Phase':0}}
        if c=='Sensor34 104': return {'FishWeightRegression':{'Phase':0}}
        if c=='Sensor34 102': return {'FishWeightValidation':dict(Available=1,Valid=1,Stable=1,StableSamples=3)}
        raise AssertionError(c)
    baseline={c:read(c) for c in ('FishVersion','Sensor34 3','Status 11','Sensor34 104')}
    def prompt(msg):
        phase[0]+=1
        return 'NO' if case=='cancel' else ('OFF' if phase[0]==1 else 'ON')
    def safety(read):
        if phase[0]==2 and case=='unsafe': raise RuntimeError('unsafe')
    args=(read,baseline,tmp_path,safety,lambda *a,**kw:None)
    kwargs=dict(clock=lambda:t[0],sleep=lambda s:t.__setitem__(0,t[0]+s),prompt=prompt)
    if case=='pass':
        run_power_cycle(*args,**kwargs)
        assert (tmp_path/'power-cycle.json').exists()
    else:
        with pytest.raises(RuntimeError): run_power_cycle(*args,**kwargs)
        assert not (tmp_path/'power-cycle.json').exists()
