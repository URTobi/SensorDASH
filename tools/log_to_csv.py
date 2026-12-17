#!/usr/bin/env python3
"""SensorDASH v1/v2/v3 nach CSV (nur Python-Standardbibliothek)."""
import argparse
import csv
from datetime import datetime, timedelta
import math
import struct
import sys
import zlib
from pathlib import Path

FORMATS = {"v1": struct.Struct("<IfffI"),
           "v2": struct.Struct("<IfffII"),
           "v3": struct.Struct("<QfffIII")}
MIN_STAMP, MAX_STAMP = 946684800, 4102444799
EPOCH = datetime(1970, 1, 1)  # lokale Kalenderfelder, nicht UTC.

def unpack(raw, version):
    rec = FORMATS[version]
    if len(raw) != rec.size:
        return None
    data = rec.unpack(raw)
    if not data[0] or zlib.crc32(raw[:-4]) != data[-1]:
        return None
    stamp = data[4] if version != "v1" else 0
    ms = data[5] if version == "v3" else 0
    if stamp:
        if not MIN_STAMP <= stamp <= MAX_STAMP or ms > 999:
            return None
    elif ms:
        return None
    tick = data[0] if version == "v3" else data[0]*1000
    if tick > (2**63-1)-1000:
        return None
    return (tick, *data[1:4], stamp, ms)

def detect(source):
    name = source.name.lower()
    for version in FORMATS:
        if name == f"sensordash-{version}.bin":
            return version
    with source.open("rb") as f:
        block = f.read(32 * 16)
    scores = {version:sum(unpack(block[i:i+rec.size], version) is not None
                          for i in range(0,len(block)-rec.size+1,rec.size))
              for version,rec in FORMATS.items()}
    ranked=sorted(scores,key=scores.get,reverse=True)
    if scores[ranked[0]] == scores[ranked[1]]:
        raise ValueError(f"{source.name}: Format nicht eindeutig, --format v1/v2/v3 angeben.")
    return ranked[0]

def convert(source: Path, destination: Path, german=False, version=None, legacy=None):
    old=[] if legacy is None else ([legacy] if isinstance(legacy,Path) else list(legacy))
    paths=old+[source]
    if len({p.resolve() for p in paths+[destination]}) != len(paths)+1:
        raise ValueError("Alle Quellen und das Ziel muessen verschieden sein.")
    for p in paths:
        if not p.is_file():
            raise ValueError(f"{p}: Quelldatei fehlt.")
    version=version or detect(source)
    sources=[(p,detect(p)) for p in old]+[(source,version)]
    if any(int(a[1][1])>=int(b[1][1]) for a,b in zip(sources,sources[1:])):
        raise ValueError("Altlogs in aufsteigender Format-Reihenfolge angeben (v1, v2, v3).")
    count=errors=last_tick=0
    decimal="," if german else "."

    def number(x):
        if not math.isfinite(x):
            return ""
        s=f"{x:.7g}"
        return s.replace(".",decimal)
    def operating(tick):
        seconds,ms=divmod(tick,1000)
        return f"{seconds}{decimal}{ms:03d}" if ms else str(seconds)

    with destination.open("w",newline="",encoding="utf-8-sig" if german else "utf-8") as dst:
        out=csv.writer(dst,delimiter=";" if german else ",")
        out.writerow(["datum","uhrzeit","betrieb_s","temperatur_c","feuchte_prozent","druck_hpa"])
        for path,fmt in sources:
            rec=FORMATS[fmt]
            with path.open("rb") as src:
                while True:
                    raw=src.read(rec.size)
                    if not raw:
                        break
                    data=unpack(raw,fmt)
                    if data is None or data[0]<=last_tick:
                        errors+=1
                        if len(raw)!=rec.size:
                            break
                        continue
                    tick,t,h,p,stamp,ms=data
                    last_tick=tick
                    date=time=""
                    if stamp:
                        civil=EPOCH+timedelta(seconds=stamp)
                        date=civil.strftime("%d.%m.%Y" if german else "%Y-%m-%d")
                        time=civil.strftime("%H:%M:%S")
                        if fmt=="v3":
                            time+=f"{decimal}{ms:03d}"
                    out.writerow([date,time,operating(tick),number(t),number(h),number(p)])
                    count+=1
    print(f"{count} Records exportiert; {errors} fehlerhafte/unvollstaendige/ueberlappende Records ignoriert.")
    if errors:
        print("Originaldatei aufbewahren und SD-Karte bzw. Reihenfolge pruefen.",file=sys.stderr)
    return count,errors

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    parser.add_argument("destination",type=Path)
    parser.add_argument("--excel-de",action="store_true",help="Semikolon + Dezimalkomma + deutsches Datum")
    parser.add_argument("--format",choices=FORMATS,help="Dateiformat explizit vorgeben")
    parser.add_argument("--legacy",type=Path,action="append",help="Chronologischer Altlog v1/v2 vor dem neuen Log; wiederholbar")
    args=parser.parse_args()
    try:
        convert(args.source,args.destination,args.excel_de,args.format,args.legacy)
    except (OSError,ValueError) as exc:
        parser.exit(1,f"Fehler: {exc}\n")
