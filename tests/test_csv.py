"""Tests des v1/v2/v3-CSV-Exports inklusive Schaltjahr, Uhrkorrektur, Altbestand."""
import csv
import struct
import sys
import tempfile
import zlib
from datetime import datetime
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from log_to_csv import convert, detect

def record(tick, stamp=None):
    raw=struct.pack("<Ifff",tick,23.5,50.0,980.25)
    if stamp is not None:
        raw+=struct.pack("<I",stamp)
    return raw+struct.pack("<I",zlib.crc32(raw))

def record3(tick_ms,stamp,ms):
    raw=struct.pack("<QfffII",tick_ms,23.5,50.0,980.25,stamp,ms)
    return raw+struct.pack("<I",zlib.crc32(raw))

def stamp(civil):
    return int((civil-datetime(1970,1,1)).total_seconds())

with tempfile.TemporaryDirectory() as d:
    d=Path(d)
    old=d/"sensordash-v1.bin"
    new=d/"sensordash-v2.bin"
    old.write_bytes(record(1))
    first=stamp(datetime(2024,2,29,23,59,59))
    bad=bytearray(record(6,first));bad[4]^=1
    new.write_bytes(record(2,0)+record(3,first)+record(4,first+1)
                    +record(5,first-3600)+bad+b"partial")
    dest=d/"messwerte.csv"
    assert convert(new,dest,True,legacy=old)==(5,2)
    with dest.open(encoding="utf-8-sig",newline="") as f:
        rows=list(csv.reader(f,delimiter=";"))
    assert rows[0]==["datum","uhrzeit","betrieb_s","temperatur_c","feuchte_prozent","druck_hpa"]
    assert rows[1]==["","","1","23,5","50","980,25"]
    assert rows[2][:3]==["","","2"]
    assert rows[3][:3]==["29.02.2024","23:59:59","3"]
    assert rows[4][:3]==["01.03.2024","00:00:00","4"]
    assert rows[5][:3]==["29.02.2024","22:59:59","5"]
    renamed=d/"kopie.bin";renamed.write_bytes(new.read_bytes())
    assert detect(renamed)=="v2"
    assert convert(renamed,dest)==(4,2)
    with dest.open(newline="") as f:
        rows=list(csv.reader(f))
    assert rows[2][:3]==["2024-02-29","23:59:59","3"]
    assert convert(old,dest)==(1,0)
    newest=d/"sensordash-v3.bin"
    newest.write_bytes(record3(6000,0,0)+record3(6200,first,200)+record3(6400,first,400)
                       +record3(6600,first,600)+record3(6800,first,800)+record3(7000,first+1,0))
    assert convert(newest,dest,True,legacy=[old,new])==(11,2)
    with dest.open(encoding="utf-8-sig",newline="") as f:
        rows=list(csv.reader(f,delimiter=";"))
    assert rows[6][:3]==["","","6"]
    assert rows[7][:3]==["29.02.2024","23:59:59,200","6,200"]
    assert rows[10][:3]==["29.02.2024","23:59:59,800","6,800"]
    assert rows[11][:3]==["01.03.2024","00:00:00,000","7"]
    renamed.write_bytes(newest.read_bytes())
    assert detect(renamed)=="v3"
    assert convert(renamed,dest)==(6,0)
    with dest.open(newline="") as f:
        rows=list(csv.reader(f))
    assert rows[2][:3]==["2024-02-29","23:59:59.200","6.200"]
print("CSV: Datum/Uhrzeit, v1/v2/v3, Millisekunden, Excel-DE, Uhrkorrektur, CRC OK.")
