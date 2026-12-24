"""V67/V68/V69/V70 passive telemetry capture. Run with --replay FILE to check legacy logs."""
import argparse
import csv
import ctypes as c
from datetime import datetime
from pathlib import Path
import struct
import time


class Detector:
    def __init__(self):
        self.prev = None
        self.high = 0
        self.armed = self.done = self.fault = False
        self.low = []

    def feed(self, t, mv, fault, gap=False):
        if self.prev is not None and t < self.prev:
            self.__init__()
        events = []
        if self.prev is not None and (gap or t-self.prev > 2):
            events.append(f'gap_from_{self.prev}')
            self.high = 0
            self.low.clear()
        self.prev = t
        if mv >= 53000:
            self.high += 1
            self.armed |= self.high >= 3
            self.low.clear()
        else:
            self.high = 0
            if self.armed and not self.done:
                self.low.append(t)
                if len(self.low) == 3:
                    events.append(f'first_observed_low_{self.low[0]}')
                    self.done = True
        if fault and not self.fault:
            events.append(f'fault_{fault:02x}')
            self.fault = True
        return ','.join(events)


def replay(path):
    detector = Detector()
    for line in path.read_text().splitlines():
        if not line.strip():
            continue
        a = line.split(' ')
        result = detector.feed(int(a[0]), int(a[1]), int(a[13][:2] or '0', 16))
        if result:
            print(a[:3], result)


def capture(seconds):
    out = Path(__file__).resolve().parents[3]/'captures'/datetime.now().strftime('MPPT_%Y%m%d_%H%M%S')
    out.mkdir(parents=True)
    print(out, flush=True)
    d = c.WinDLL('C:/Windows/System32/PCANBasic.dll')
    h = 0x51
    rc = d.CAN_Initialize(h, 0x031c, 0, 0, 0)
    if rc:
        raise SystemExit(hex(rc))
    try:
        with (out/'frames.csv').open('x', newline='', buffering=1) as raw, (out/'trend.csv').open('x', newline='', buffering=1) as trend:
            frames, rows = csv.writer(raw), csv.writer(trend)
            frames.writerow(['host_s','id','data'])
            rows.writerow('host_s uptime_s out_mv in_mv cmd cap reason pulses max_deciC thermal_stops fault version event min_ticks max_ticks mean_ticks_x100 updates starts'.split())
            detector = Detector()
            buf = c.create_string_buffer(32)
            start = time.monotonic()
            last = prev = None
            batch = {}
            while True:
                now = time.monotonic()-start
                if 0x139 in batch or (batch and now-last > .8):
                    a, batch = batch, {}
                    if 0x146 in a:
                        mv, pv, t, cmd, _ = struct.unpack('<HHHBB', a[0x146])
                        def field(k, offset, fmt='B'):
                            return struct.unpack_from('<'+fmt, a[k], offset)[0] if k in a else None
                        fault = field(0x142,0)
                        event = detector.feed(t,mv,fault,prev is not None and last-prev > .85)
                        prev = last
                        row = [round(last,3), t,mv,pv,cmd,field(0x14d,7),field(0x147,4),
                               field(0x13b,2,'H'),field(0x14c,2,'h'),field(0x14d,0,'H'),
                               fault,field(0x12f,0),event]
                        row.extend([field(0x14e,i,fmt) for i,fmt in
                                    [(0,'B'),(1,'B'),(2,'H'),(4,'H'),(6,'H')]]
                                   if field(0x12f,0) in (68,69,70) else [None]*5)
                        rows.writerow(row)
                        if event or last < 3:
                            print(row,flush=True)
                if now >= seconds:
                    break
                rc = d.CAN_Read(h,buf,None)
                if rc == 32:
                    time.sleep(.002)
                    continue
                if rc:
                    raise RuntimeError(hex(rc))
                k, flags, size = struct.unpack_from('<IBB',buf)
                if flags or not 0x123 <= k <= 0x14f:
                    continue
                data = buf.raw[6:6+size]
                frames.writerow([round(now,6),hex(k),data.hex()])
                if len(data) == 8:
                    if k == 0x14c:
                        batch.clear()
                    batch[k] = data
                    last = now
    finally:
        d.CAN_Uninitialize(h)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--replay', type=Path)
    parser.add_argument('--seconds', type=int, default=900)
    args = parser.parse_args()
    if args.replay:
        replay(args.replay)
    else:
        capture(args.seconds)
