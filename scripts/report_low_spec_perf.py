#!/usr/bin/env python3
"""Summarize an explicitly selected interval of a real Windows capture, not a benchmark simulation."""
import argparse
import csv
import json
import math
from pathlib import Path

FIELDS = ('elapsed_us','interval_us','present_ok','working_set_bytes','private_bytes','backbuffer_width','backbuffer_height','profile','native_gui_requested','greedy_requested')

def report(path, start=0., end=None):
    if not math.isfinite(start) or start < 0 or (end is not None and (not math.isfinite(end) or end <= start)):
        raise ValueError('Invalid selection interval')
    selected=[]; previous=0
    with Path(path).open(newline='',encoding='ascii') as f:
        reader=csv.DictReader(f)
        if tuple(reader.fieldnames or [])!=FIELDS: raise ValueError('Unexpected capture schema')
        for raw in reader:
            if None in raw or any(v is None for v in raw.values()): raise ValueError('Incomplete row')
            row=tuple(int(raw[k]) for k in FIELDS)
            t,dt,ok,ws,priv,w,h,profile,gui,greedy=row
            if t<=previous or dt!=t-previous or ok not in (0,1) or ws < -1 or priv < -1 or w<=0 or h<=0 or profile not in (-1,0,1,2,3) or gui not in (0,1) or greedy not in (0,1):
                raise ValueError('Invalid capture record or missing frame')
            previous=t
            # Only include complete frame intervals inside the chosen range.
            if t-dt>=start*1e6 and (end is None or t<=end*1e6): selected.append(row)
    if not selected: raise ValueError('No complete frame intervals in selection')
    seconds=sum(r[1] for r in selected)/1e6
    successes=sum(r[2] for r in selected)
    # Intervals include time spent in failed presents, stalls and event processing.
    # Percentiles use time between attempts, not GPU execution time.
    times=sorted(r[1]/1000 for r in selected)
    percentile=lambda q: times[max(0,math.ceil(q*len(times))-1)]
    ws=[r[3] for r in selected if r[3]>=0]; private=[r[4] for r in selected if r[4]>=0]
    return {'status':'MEASUREMENT_ONLY_NOT_CERTIFICATION','seconds':round(seconds,6),'attempts':len(selected),'successful_present_calls':successes,'failed_present_calls':len(selected)-successes,'successful_present_fps':round(successes/seconds,3),'frame_interval_p50_ms':percentile(.5),'frame_interval_p95_ms':percentile(.95),'frame_interval_p99_ms':percentile(.99),'peak_sampled_working_set_mib':round(max(ws)/2**20,3) if ws else None,'peak_sampled_private_mib':round(max(private)/2**20,3) if private else None,'memory_samples':len(ws),'backbuffer_sizes':sorted({f'{r[5]}x{r[6]}' for r in selected}),'profiles':sorted({r[7] for r in selected}),'native_gui_requested':sorted({r[8] for r in selected}),'greedy_requested':sorted({r[9] for r in selected}),'note':'Includes menus/loading unless selected out. Memory is sampled, not total system RAM or VRAM. Experimental requests may fall back. No proof of visual correctness or gameplay.'}

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('capture',type=Path);p.add_argument('--start',type=float,default=0);p.add_argument('--end',type=float);a=p.parse_args()
    try: print(json.dumps(report(a.capture,a.start,a.end),indent=2))
    except (OSError,ValueError) as e: p.exit(1,f'ERROR: {e}\n')
if __name__=='__main__':main()
