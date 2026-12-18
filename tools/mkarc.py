import struct,zlib,hashlib,sys
cand=int(sys.argv[1])
def unhpk(d):
    n=struct.unpack_from("<I",d,0)[0]
    p=4
    out=b""
    for i in range(n):
        if p+12>len(d): break
        chk,us,cs=struct.unpack_from("<3I",d,p)
        if cs==0:
            out+=d[p+12:p+12+us]
            p+=12+us
            continue
        try: out+=zlib.decompress(d[p+12:p+12+cs])
        except Exception: pass
        p+=12+cs
    return out
raw=unhpk(open("hpk/r_sna01.hpk","rb").read())
q=raw.find(b"Mtar")
while q>=0:
    bo,co,ds,bl=struct.unpack_from("<4I",raw,q+4)
    if bo==57 and co>200: break
    q=raw.find(b"Mtar",q+1)
bones,count,dstart,blk=struct.unpack_from("<4I",raw,q+4)
tb3=q+dstart-(count+1)*8
o,z=struct.unpack_from("<II",raw,tb3+cand*8)
b=raw[q+dstart+o:q+dstart+o+z]
h=struct.unpack_from("<16I",b,0)
hdr=h[4]
du=h[5]
raw406 = len(sys.argv)>2 and sys.argv[2]=="raw"
if raw406:
    nb=bytearray(b)
else:
    nb=bytearray(b[:292])+bytearray(b[hdr:])
if not raw406: struct.pack_into("<I",nb,16,292)
want=((406 if raw406 else 292)+du*2+15)//16*16
while len(nb)<want: nb.append(0)
nb=bytes(nb[:want])
print("kandidat "+str(cand)+": frames="+str(h[3])+" hdrsz="+str(hdr)+"->292 size="+str(len(nb)))
m=open("006891cc_patched.mtar","rb").read()
vb,vc,vd,vk=struct.unpack_from("<4I",m,4)
vt=vd-(vc+1)*8
ents=[struct.unpack_from("<II",m,vt+i*8) for i in range(vc)]
blobs=[m[vd+x:vd+x+y] for x,y in ents]
blobs[4]=nb
out=bytearray(m[:vt])
run=0
for x in blobs:
    out+=struct.pack("<II",run,len(x))
    run+=len(x)
out+=struct.pack("<II",0,0)
for x in blobs: out+=x
struct.pack_into("<I",out,12,vt+(vc+1)*8)
paths=["/assets/mtar/us/006891cc.mtar"]
files=[("\n".join(paths)+"\n").encode(),bytes(out)]
bsz=65536
blocks=[]
comp=[]
for f in files:
    for i in range(0,len(f),bsz):
        ch=f[i:i+bsz]
        c=zlib.compress(ch,9)
        if len(c)>=len(ch):
            blocks.append(0)
            comp.append(ch)
        else:
            blocks.append(len(c))
            comp.append(c)
N=len(files)
toclen=32+N*30+len(blocks)*2
res=bytearray(b"PSAR"+struct.pack(">HH",1,4)+b"zlib"+struct.pack(">IIIII",toclen,30,N,bsz,2))
bi=0
off=toclen
for k,f in enumerate(files):
    n2=(len(f)+bsz-1)//bsz
    hh=b"\x00"*16 if k==0 else hashlib.md5(paths[k-1].encode()).digest()
    res+=hh+struct.pack(">I",bi)+len(f).to_bytes(5,"big")+off.to_bytes(5,"big")
    off+=sum(len(comp[bi+j]) for j in range(n2))
    bi+=n2
for x in blocks: res+=struct.pack(">H",x)
for c in comp: res+=c
open("mgs3cw.psp2arc","wb").write(bytes(res))
print("archiv fertig: "+str(len(res))+" B")
