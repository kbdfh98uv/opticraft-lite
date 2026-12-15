import tempfile
from pathlib import Path
from report_low_spec_perf import report, FIELDS
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)/'capture.csv'
    header=','.join(FIELDS)+'\n'
    lines=['25000,25000,1,1048576,2097152,480,270,3,0,0','50000,25000,1,-1,-1,480,270,3,0,0','100000,50000,0,3145728,4194304,480,270,3,0,0']
    p.write_text(header+'\n'.join(lines)+'\n')
    r=report(p); assert r['successful_present_fps']==20 and r['failed_present_calls']==1 and r['frame_interval_p95_ms']==50 and r['peak_sampled_working_set_mib']==3
    r=report(p,.025,.05);assert r['successful_present_fps']==40 and r['peak_sampled_working_set_mib'] is None
    for bad in [header+lines[1],header+lines[0]+'\n1,2',header+lines[0].replace(',480,270,',',0,270,')]:
        p.write_text(bad)
        try: report(p)
        except ValueError: pass
        else: raise AssertionError('malformed capture accepted')
print('Capture reports, time window, failed presents, unavailable memory, corruption: PASS')
