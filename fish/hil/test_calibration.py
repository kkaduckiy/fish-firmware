import pytest
from calibration import checkpoint, compare

@pytest.mark.parametrize('case',['pass','busy','changed','invalid','stats'])
def test_checkpoint(tmp_path,case):
    cfg=dict(Ref=350,Cal=400,Prec=1,Max=20000,Tare=-211,AbsConvA=0,AbsConvB=0)
    if case=='invalid': cfg['Cal']=0
    baseline={'Sensor34 3':{'Sensor34':cfg},'FishVersion':{'FishVersion':'0.5.0'}}
    data={'Sensor34 98':{'FishHxStats':{'Phase':1 if case=='stats' else 2}},'Sensor34 107':{'FishCalibration':{'Phase':1 if case=='busy' else 0}},'Sensor34 3':{'Sensor34':dict(cfg,Tare=0) if case=='changed' else cfg},'Status 11':{'StatusSTS':{'UptimeSec':100}}}
    def weight(read,expected_grams): assert expected_grams==0
    if case=='pass':
        result=checkpoint(data.__getitem__,baseline,tmp_path,lambda _:None,weight,0)
        compare(result,result)
        assert (tmp_path/'calibration-checkpoint.json').exists()
    else:
        with pytest.raises(RuntimeError): checkpoint(data.__getitem__,baseline,tmp_path,lambda _:None,weight,0)

def test_compare_changed():
    with pytest.raises(RuntimeError): compare({'version':'0.5.0','calibration':{'Cal':1}},{'version':'0.5.0','calibration':{'Cal':2}})
