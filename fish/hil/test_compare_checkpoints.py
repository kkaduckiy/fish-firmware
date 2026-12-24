import json
import pytest
from compare_checkpoints import verify

@pytest.mark.parametrize('case',['load','restart','same','changed','hash','failed','no_restart','wrong_load','schema'])
def test_verify(tmp_path,case):
    a,b=tmp_path/'a',tmp_path/'b'
    for i,p in enumerate((a,b)):
        p.mkdir()
        cfg=dict(Ref=350,Cal=400,Prec=1,Max=20000,Tare=-211,AbsConvA=0,AbsConvB=0)
        if i and case=='changed': cfg['Cal']=401
        if i and case=='schema': del cfg['Tare']
        restart=case in ('restart','no_restart','wrong_load')
        point=dict(calibration=cfg,version='0.4.0',uptime=10 if i and case in ('restart','wrong_load') else 100+i,expected_grams=350 if i and (not restart or case=='wrong_load') else 0)
        result=dict(mode='calibration',result='FAIL' if i and case=='failed' else 'PASS',exit_code=1 if i and case=='failed' else 0,build_sha256=('b' if i and case=='hash' else 'a')*64)
        (p/'result.json').write_text(json.dumps(result)); (p/'calibration-checkpoint.json').write_text(json.dumps(point))
    scenario='restart' if case in ('restart','no_restart','wrong_load') else 'load'
    if case in ('load','restart'): assert verify(a,b,scenario)['result']=='PASS'
    else:
        with pytest.raises((ValueError,RuntimeError)): verify(a,a if case=='same' else b,scenario)
