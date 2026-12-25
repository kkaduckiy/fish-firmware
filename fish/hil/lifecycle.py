"""Locked virtual-start rejection; never clears STOP or writes a relay."""
import json

def run_guards(read, out, safety):
    def idle():
        safety(read)
        s = read('FishStatus')['FishStatus']
        r = read('FishRegressionStatus')['FishRegressionStatus']
        if (s['PhysicalActuation'] is not False or s['VirtualOn'] is not False
                or s['ExecutionPhase'] not in ('IDLE','COMPLETED','INTERRUPTED')
                or r['Phase'] not in ('IDLE','PASS','CANCELLED','FAIL')):
            raise RuntimeError('Virtual execution not quiescent')
        return s, r
    idle()
    results = {}
    try:
        for cmd in ('FishTestStart','FishRegressionStart'):
            reply = read(cmd)
            if reply.get(cmd) is not False:
                raise RuntimeError('Locked start not rejected: '+cmd)
            idle()
            results[cmd] = 'REJECTED'
    finally:
        if read('FishEmergencyStop').get('FishEmergencyStop') is not True:
            raise RuntimeError('STOP confirmation missing')
        idle()
    (out/'lifecycle-guards.json').write_text(json.dumps(results,indent=2),encoding='utf-8')
