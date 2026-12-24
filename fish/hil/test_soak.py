import json
import pytest
from soak import run_soak

@pytest.mark.parametrize('case', ['pass','pending','drop','reboot','unsafe','calibration','busy'])
def test_soak(tmp_path,case):
    t=[0]
    def status(): return dict(UptimeSec=100+t[0] if case!='reboot' or t[0]==0 else 0,MqttCount=1,Wifi={'LinkCount':1})
    def read(c):
        if c=='Sensor34 98': return {'FishHxStats':{'Phase':1 if case=='busy' else 0}}
        if c=='FishMemory': return {'FishMemory':{'HeapBytes':12000-(500 if case=='drop' and t[0]>43200 else 0)}}
        if c=='Status 11': return {'StatusSTS':status()}
        if c=='Sensor34 3': return {'Ref':50 if case=='calibration' else 350}
        raise AssertionError(c)
    def safety(r):
        if case=='unsafe' and t[0]>0: raise RuntimeError('Safety')
    def run(): run_soak(read,{'Status 11':{'StatusSTS':status()},'Sensor34 3':{'Ref':350}},tmp_path,safety,lambda r,expected_grams:None,duration=86400,interval=30,max_drop=None if case=='pending' else 100,clock=lambda:t[0],sleep=lambda n:t.__setitem__(0,t[0]+n))
    if case=='pass':
        run(); assert t[0]==86400; assert json.loads((tmp_path/'soak-summary.json').read_text())['samples']==2881
    else:
        with pytest.raises(RuntimeError): run()
        if case=='pending': assert json.loads((tmp_path/'soak-summary.json').read_text())['acceptance']=='PENDING_THRESHOLD'
