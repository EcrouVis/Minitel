import numpy as np
from PIL import Image

def test_rom(dump):
    #R6: -- -- B6 C6 C5 C4 C3 C2
    #R7: B4 B5 S3 S2 S1 S0 C1 C0
    for i in range(0x8000):
        if dump[i]!=dump[i|0x8000]:
            if ((i&0x003C)>=(10<<2)):#slice outside the accepted range
                print("W: R6 bit 7 should have no effect: dump["+str(hex(i))+"]!=dump["+str(hex(i|0x8000))+"]")
            else:
                raise Exception("R6 bit 7 should have no effect: dump["+str(hex(i))+"]!=dump["+str(hex(i|0x8000))+"]")
    print("R6 bit 7 OK")
    for i in range(0x4000):
        if dump[i]!=dump[i|0x4000]:
            if ((i&0x003C)>=(10<<2)):
                print("W: R6 bit 6 should have no effect: dump["+hex(i)+"]!=dump["+hex(i|0x4000)+"]")
            else:
                raise Exception("R6 bit 6 should have no effect: dump["+hex(i)+"]!=dump["+hex(i|0x4000)+"]")
    print("R6 bit 6 OK")
    for i in range(0x2000):
        if dump[i]!=dump[i|0x2000]:
            if ((i&0x003C)>=(10<<2)):
                print("W: R6 bit 5 should have no effect: dump["+hex(i)+"]!=dump["+hex(i|0x2000)+"]")
            else:
                raise Exception("R6 bit 5 should have no effect: dump["+hex(i)+"]!=dump["+hex(i|0x2000)+"]")
    print("R6 bit 5 OK")
    for r6 in range(0x20):
        for r7 in range(0x40):
            i=r7|(r6<<8)
            if dump[i]!=dump[i|0x80]:
                if ((i&0x003C)>=(10<<2)):
                    print("W: R7 bit 7 should have no effect if R7 bit 6 is 0: dump["+hex(i)+"]!=dump["+hex(i|0x80)+"]")
                else:
                    raise Exception("R7 bit 7 should have no effect if R7 bit 6 is 0: dump["+hex(i)+"]!=dump["+hex(i|0x80)+"]")
    print("R7 bit 7 when R7 bit 6 is 0 OK")
    
    for C in range(32,128):#char outside the accepted range
        r6=C>>2
        r7=0xC0|(C&0x03)
        for S in range(10):
            i=(r6<<8)|r7|(S<<2)
            if dump[i]!=0:
                print("W: GOE char "+str(C)+" slice "+str(S)+" is not 0: dump["+hex(i)+"]=="+hex(dump[i]))
    print("GOE [32,128[ OK")

    for C in range(128):
        r6=C>>2
        r7=0xC0|(C&0x03)
        for S in range(10,16):#slice outside the accepted range
            i=(r6<<8)|r7|(S<<2)
            if dump[i]!=0:
                print("W: char "+str(C)+" slice "+str(S)+" is not 0: dump["+hex(i)+"]=="+hex(dump[i]))
    print("slice [10,16[ OK")

def extract_charset(dump):
    cs=np.zeros((10*3,8*128),dtype=bool)
    for i in range(128*2+32):
        Bh=(i>>7)+1
        C=i&0x7F
        ox=C*8
        oy=(Bh-1)*10
        r6=C>>2
        r7=(C&0x03)|([0,2,1,3][Bh]<<6)
        for S in range(10):
            p=(r6<<8)|r7|(S<<2)
            d=dump[p]
            for j in range(8):
                cs[oy+S,ox+j]=(d>>j)&1
    img = Image.fromarray(cs).convert("1")
    img.show()
    img.save("../m12/dump/TS9347_Texture_Character_Set.bmp")
    
if __name__=="__main__":
    f=open("../m12/dump/dump_TS9347_rom.bin",mode="rb")
    dump=f.read()
    f.close()
    test_rom(dump)
    extract_charset(dump)
