#!/usr/bin/env python3
"""ZeroEnvelope app icon generator — pure stdlib, deterministic.
Academy mark geometry/palette: warm-charcoal squircle, brass diamond,
ink cut, paper glyph (own drawing, no template/runtime art)."""
import struct, sys, zlib
from pathlib import Path

CHARCOAL_TOP=(42,38,32); CHARCOAL_BOT=(22,21,19); EDGE=(53,48,42)
BRASS_HI=(222,190,128); BRASS_LO=(168,130,66); INK=(29,23,12)
PAPER=(243,239,230); TEAL=(94,200,190)
GLYPH="envelope"

def lerp(a,b,t): return tuple(round(a[i]+(b[i]-a[i])*t) for i in range(3))

def glyph(x,y,cx,cy,S):
    """Return colour or None. Coordinates in supersampled space."""
    u=(x-cx)/(S/1024); v=(y-cy)/(S/1024)
    if GLYPH=="pad":
        # d-pad cross (ink) left, four buttons (teal) right, over body
        if (-72<=u<=-52 and -30<=v<=6) or (-80<=u<=-44 and -20<=v<=-4):
            return INK
        for bx,by in ((62,-34),(62,10),(40,-12),(84,-12)):
            if (u-bx)**2+(v-by)**2<=13**2: return TEAL
        if -108<=u<=108 and -52<=v<=34:
            return PAPER
        for gx in (-92,92):
            if (u-gx)**2+(v-44)**2<=42**2: return PAPER
        return None
    # envelope: paper rect, ink flap V, teal seal dot
    if -118<=u<=118 and -76<=v<=76:
        flap = abs(v - (-76 + (118-abs(u))*0.62))
        if flap<=8 and v<4: return INK
        if u*u+(v-2)**2<=22**2: return TEAL
        return PAPER
    return None
    # envelope: paper rect, ink flap V, teal seal dot
    if -150<=u<=150 and -96<=v<=96:
        flap = abs(v - (-96 + (150-abs(u))*0.62))
        if flap<=9 and v<10: return INK
        if u*u+(v-6)**2<=26**2: return TEAL
        return PAPER
    return None

def render(size):
    ss=4; S=size*ss; inset=S*100/1024; radius=S*185/1024
    cx=cy=S/2; r_out=S*252/1024; r_ink=S*210/1024
    px=[]
    for y in range(S):
        row=[]
        for x in range(S):
            qx=abs(x-cx)-(cx-inset-radius); qy=abs(y-cy)-(cy-inset-radius)
            ax,ay=max(qx,0),max(qy,0)
            dist=(ax*ax+ay*ay)**0.5+min(max(qx,qy),0)-radius
            if dist>0: row.append((0,0,0,0)); continue
            col=lerp(CHARCOAL_TOP,CHARCOAL_BOT,y/max(1,S-1))
            if dist>-S*3/1024: col=EDGE
            d=abs(x-cx)+abs(y-cy)
            if d<=r_out: col=lerp(BRASS_HI,BRASS_LO,y/max(1,S-1))
            if d<=r_ink:
                col=INK
                g=glyph(x,y,cx,cy,S)
                if g: col=g
            row.append(col+(255,))
        px.append(row)
    out=[]
    for y in range(size):
        row=[]
        for x in range(size):
            acc=[0,0,0,0]
            for dy in range(ss):
                for dx in range(ss):
                    p=px[y*ss+dy][x*ss+dx]
                    for i in range(4): acc[i]+=p[i]
            row.append(tuple(round(a/(ss*ss)) for a in acc))
        out.append(row)
    return out

def png_bytes(pixels):
    h=len(pixels); w=len(pixels[0])
    raw=b"".join(b"\x00"+b"".join(struct.pack("BBBB",*p) for p in row) for row in pixels)
    def chunk(tag,data):
        c=struct.pack(">I",len(data))+tag+data
        return c+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
    ihdr=struct.pack(">IIBBBBB",w,h,8,6,0,0,0)
    return (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",ihdr)+
            chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))

def main():
    out=Path(sys.argv[1]) if len(sys.argv)>1 else Path("ZeroEnvelope.icns")
    sizes=[(b"icp4",16),(b"ic11",32),(b"icp5",32),(b"ic12",64),
           (b"ic07",128),(b"ic13",256),(b"ic08",256),
           (b"ic14",512),(b"ic09",512),(b"ic10",1024)]
    master=render(1024)
    def downsample(s):
        if s==1024: return master
        f=1024//s; out=[]
        for y in range(s):
            row=[]
            for x in range(s):
                acc=[0,0,0,0]
                for dy in range(f):
                    for dx in range(f):
                        q=master[y*f+dy][x*f+dx]
                        for i in range(4): acc[i]+=q[i]
                row.append(tuple(round(a/(f*f)) for a in acc))
            out.append(row)
        return out
    rendered={}; chunks=b""
    for ostype,s in sizes:
        if s not in rendered: rendered[s]=png_bytes(downsample(s))
        data=rendered[s]
        chunks+=ostype+struct.pack(">I",len(data)+8)+data
    out.write_bytes(b"icns"+struct.pack(">I",len(chunks)+8)+chunks)
    print(f"icon {out} {out.stat().st_size} B, {len(sizes)} payloads")

if __name__=="__main__": main()
