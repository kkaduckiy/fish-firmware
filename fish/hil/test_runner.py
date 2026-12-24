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
