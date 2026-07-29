import struct,sys
d=open(sys.argv[1],'rb').read()
magic=d[0:4]
bones,count,dstart,blk=struct.unpack_from('<4I',d,4)
print('file='+sys.argv[1]+' size='+str(len(d)))
print('magic='+repr(magic)+' bones='+str(bones)+' entries='+str(count)+' datastart='+format(dstart,'#x')+' blk='+format(blk,'#x'))
tbl=dstart-(count+1)*8
print('entrytable@'+format(tbl,'#x'))
ok=0
run=0
vers=set()
for i in range(count):
    off,sz=struct.unpack_from('<II',d,tbl+i*8)
    h=struct.unpack_from('<8I',d,dstart+off)
    vers.add(h[2])
    if (h[4]+h[5]*2+15)//16*16==sz and off==run and h[6]==bones:
        ok+=1
    run+=sz
print('konsistenz='+str(ok)+'/'+str(count)+' versionen='+str(sorted(vers))+' datenende='+format(run,'#x')+' rest='+str(len(d)-dstart-run))
print('idx  hash      frames hdrsz  datau16 bones    size')
for i in range(min(count,10)):
    off,sz=struct.unpack_from('<II',d,tbl+i*8)
    h=struct.unpack_from('<8I',d,dstart+off)
    print(' '+str(i).rjust(3)+'  '+format(h[0],'08x')+'  '+str(h[3]).rjust(6)+' '+str(h[4]).rjust(6)+' '+str(h[5]).rjust(8)+' '+str(h[6]).rjust(5)+' '+str(sz).rjust(7))
