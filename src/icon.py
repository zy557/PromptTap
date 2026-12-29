"""Build the two small Win32 icon resources from a supersampled vector mark."""
import struct
from pathlib import Path

def rounded(x, y, l, t, r, b, a):
    return max(l+a-x, 0, x-r+a)**2 + max(t+a-y, 0, y-b+a)**2 <= a*a

def pixel(x,y):
    if not rounded(x,y,0,0,32,32,8):
        return 0,0,0,0
    # Two forward-leaning quotation marks, drawn in BGRA.
    for l in (7,17):
        if rounded(x+(y-16)*0.20,y,l,8,l+8,19,1.8) or (19<=y<=24 and l-1.5<=x<l+5-(y-19)):
            return 86,249,196,255
    return 28,27,24,255

def dib(n):
    data = bytearray(struct.pack('<IiiHHIIiiII',40,n,2*n,1,32,0,n*n*4,0,0,0,0))
    for y in reversed(range(n)):
        for x in range(n):
            v = list(zip(*(pixel((x+(i+.5)/4)*32/n,(y+(j+.5)/4)*32/n)
                           for i in range(4) for j in range(4))))
            f = max(1,sum(v[3])//255)
            data.extend([sum(c)//f for c in v[:3]]+[sum(v[3])//16])
    return data + bytes(n*4)

header = struct.pack('<HHH',0,1,2)
body = bytes()
for n in (16,32):
    block = dib(n)
    header += struct.pack('<BBBBHHII',n,n,0,0,1,32,len(block),38+len(body))
    body += block
Path(__file__).with_name('app.ico').write_bytes(header+body)
