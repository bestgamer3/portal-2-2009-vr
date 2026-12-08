import struct,sys
p=sys.argv[1]; b=bytearray(open(p,'rb').read()); pos=8
while pos+60<=len(b):
 n=int(b[pos+48:pos+58]); start=pos+60
 if b[start:start+4]==b'\0\0\xff\xff':
  flags=struct.unpack_from('<H',b,start+18)[0]
  struct.pack_into('<H',b,start+18,(flags&3)|(3<<2))
 pos=start+n+(n%2)
open(p,'wb').write(b)
