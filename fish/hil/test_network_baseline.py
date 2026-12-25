import json
import pytest
from network_baseline import run_network, project_status

@pytest.mark.parametrize('case',['pass','reboot','mqtt','wifi','heap','invalid','unsafe'])
def test_network(tmp_path,case):
    n=0
    def read(cmd):
        nonlocal n
        if cmd=='FishMemory': return {'FishMemory':{'HeapBytes':0 if case=='heap' else 12000}}
        n+=1
        return {'StatusSTS':{'UptimeSec':1 if case=='reboot' and n>1 else 120+n,
            'MqttCount':n if case=='mqtt' else 1,'Time':'bad' if case=='invalid' else '2026-12-25T12:00:00',
            'Wifi':{'LinkCount':n if case=='wifi' else 1,'RSSI':72,'Signal':-64,'SSId':'private'}}}
    def safety(read):
        if case=='unsafe': raise RuntimeError('unsafe')
    if case=='pass':
        run_network(read,tmp_path,safety,sleep=lambda _:None)
        report=json.loads((tmp_path/'network-baseline.json').read_text())
        assert len(report['samples'])==3 and report['tls']=='NOT_VERIFIED'
        assert 'private' not in str(report)
    else:
        with pytest.raises((RuntimeError,ValueError)):
            run_network(read,tmp_path,safety,sleep=lambda _:None)
