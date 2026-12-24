import pytest
from runner import Client, safety, weight

def test_allowlist():
    with pytest.raises(ValueError): Client('localhost','secret').command('Power1 ON')

def test_safety():
    data={'FishSafetyStatus':{'FishSafetyStatus':{'StopLatched':True,'PhysicalActuation':False}},'Power1':{'POWER1':'OFF'},'Power2':{'POWER2':'ON'}}
    safety(data.__getitem__)
    data['Power1']['POWER1']='ON'
    with pytest.raises(RuntimeError): safety(data.__getitem__)

def test_weight():
    w={'Available':1,'Valid':1,'Stable':1,'StableSamples':3,'WeightGrams':349,'SpanGrams':0}
    weight(lambda _: {'FishWeightValidation':w})
    w['WeightGrams']=0
    with pytest.raises(RuntimeError): weight(lambda _: {'FishWeightValidation':w})

from runner import load_password

def test_env_literal(tmp_path):
    p=tmp_path/'.env'
    p.write_text('# comment\nFISH_DEVICE_PASSWORD=a=b#c\n')
    assert load_password(p)=='a=b#c'

@pytest.mark.parametrize('value', ['', 'FISH_DEVICE_PASSWORD=CHANGE_ME', 'FISH_DEVICE_PASSWORD= ', 'BAD=x', 'FISH_DEVICE_PASSWORD=a\nFISH_DEVICE_PASSWORD=b'])
def test_env_invalid(tmp_path,value):
    p=tmp_path/'.env'; p.write_text(value)
    with pytest.raises(ValueError): load_password(p)
