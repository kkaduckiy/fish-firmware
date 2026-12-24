import pytest
from fault_recovery import run_fault

@pytest.mark.parametrize('case',['pass','busy','missing','changed','reboot','timeout'])
def test_fault(tmp_path,case):
    t=[0]; active=[False]
    cfg=dict(Ref=350,Cal=400,Prec=1,Max=20000,Tare=-211,AbsConvA=0,AbsConvB=0)
    base={'Sensor34 3':{'Sensor34':cfg},'FishVersion':{'FishVersion':'0.4.0'}}
    def read(cmd):
        if cmd=='Sensor34 91': active[0]=True
        fault=active[0] and (t[0]<20 or case=='timeout')
        recovered=active[0] and not fault
        if cmd in ('Sensor34 90','Sensor34 91'):
            return {'FishHxStatus':dict(Injected=int(fault or case=='busy'),Initialized=int(not fault),Timeouts=int(recovered),Inits=1+int(recovered))}
        if cmd=='Sensor34 102': return {'FishWeightValidation':dict(Available=int(not fault or case=='missing'),Valid=int(not fault or case=='missing'),Stable=int(not fault))}
        if cmd=='Sensor34 98': return {'FishHxStats':{'Phase':0}}
        if cmd=='Sensor34 107': return {'FishCalibration':{'Phase':0}}
        if cmd=='Sensor34 3': return {'Sensor34':dict(cfg,Tare=0) if recovered and case=='changed' else cfg}
        if cmd=='Status 11': return {'StatusSTS':{'UptimeSec':0 if active[0] and case=='reboot' else 100+t[0]}}
        raise AssertionError(cmd)
    args=(read,base,tmp_path,lambda _:None,lambda *a,**k:None,lambda:t[0],lambda s:t.__setitem__(0,t[0]+s))
    if case=='pass':
        run_fault(*args)
        assert (tmp_path/'fault-recovery.json').exists()
    else:
        with pytest.raises(RuntimeError): run_fault(*args)
