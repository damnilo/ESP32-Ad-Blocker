
from pathlib import Path
import urllib.request

URL = "https://raw.githubusercontent.com/StevenBlack/hosts/master/hosts"
OUT = Path(__file__).resolve().parents[1] / "firmware" / "data" / "blocklist.bin"

FNV_OFFSET = 14695981039346656037
FNV_PRIME = 1099511628211
MASK64 = (1 << 64) - 1
SKIP = {"localhost", "localhost.localdomain", "local", "broadcasthost", "ip6-localhost", "ip6-loopbacl"}

def fnv1a64(name):
    h = FNV_OFFSET
    
    for b in name.encode("ascii"):
        h ^= b
        h = (h * FNV_PRIME) & MASK64

    return h

def domain_of(line):
    line = line.strip()
    
    if line == "" or line[0] == "#":
        return None
    
    parts = line.split()

    if len(parts) < 2:
        return None
    
    name = parts[1].lower().rstrip(".")

    if name in SKIP or name == "":
        return None

    return name

text = urllib.request.urlopen(URL, timeout=60).read().decode("utf-8", "replace")
names = set()

for line in text.splitlines():
    name = domain_of(line)

    if name != None:
        names.add(name)

hashes = sorted(fnv1a64(name) for name in names)

OUT.parent.mkdir(parents=True, exist_ok=True)

with OUT.open("wb") as f:
    for h in hashes:
        f.write(h.to_bytes(8, "little"))

print(len(hashes), "domains ->", OUT)
