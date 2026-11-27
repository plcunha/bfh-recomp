import struct
OPS={0x00:'End',0x04:'NextFrame',0x06:'Play',0x07:'Stop',0x08:'ToggleQuality',0x0A:'Add',0x0B:'Subtract',0x0C:'Multiply',0x0D:'Divide',0x0E:'Equals',0x0F:'Less',0x10:'And',0x11:'Or',0x12:'Not',0x13:'StringEquals',0x14:'StringLength',0x15:'StringExtract',0x17:'Pop',0x18:'ToInteger',0x1C:'GetVariable',0x1D:'SetVariable',0x1E:'SetTarget2' if False else 'SetTarget2',0x20:'SetTarget2',0x21:'StringAdd',0x22:'GetProperty',0x23:'SetProperty',0x24:'CloneSprite',0x25:'RemoveSprite',0x26:'Trace',0x2A:'Throw',0x3A:'Delete',0x3B:'Delete2',0x3C:'DefineLocal',0x3D:'CallFunction',0x3E:'Return',0x3F:'Modulo',0x40:'NewObject',0x41:'DefineLocal2',0x42:'InitArray',0x43:'InitObject',0x44:'TypeOf',0x45:'TargetPath',0x46:'Enumerate',0x47:'Add2',0x48:'Less2',0x49:'Equals2',0x4A:'ToNumber',0x4B:'ToString',0x4C:'PushDuplicate',0x4D:'StackSwap',0x4E:'GetMember',0x4F:'SetMember',0x50:'Increment',0x51:'Decrement',0x52:'CallMethod',0x53:'NewMethod',0x60:'BitAnd',0x61:'BitOr',0x62:'BitXor',0x63:'BitLShift',0x64:'BitRShift',0x66:'StrictEquals',0x67:'Greater',0x87:'StoreRegister',0x88:'ConstantPool',0x8A:'Throw2',0x8B:'SetTarget',0x8C:'GotoFrame',0x8E:'DefineFunction2',0x94:'With',0x96:'Push',0x99:'Jump',0x9A:'GetURL',0x9B:'DefineFunction',0x9D:'If',0x9E:'Call',0x9F:'GotoFrame2',0xA0:'WaitForFrame'}
def parse(d,pool,indent=0,base=0,depth=0,out=None):
    if out is None: out=[]
    p=0
    while p<len(d):
        op=d[p]; start=p; p+=1; a=''
        nm=OPS.get(op)
        try:
            if op==0x96:
                n=struct.unpack('<H',d[p:p+2])[0]; p+=2; end=p+n
                items=[]
                while p<end:
                    t=d[p]; p+=1
                    if t==0:
                        s=d[p:].split(b'\0',1)[0]; p+=len(s)+1; items.append(repr(s.decode('latin1')))
                    elif t==1: items.append('%.6g'%struct.unpack('<f',d[p:p+4])[0]); p+=4
                    elif t==2: items.append('null')
                    elif t==3: items.append('undefined')
                    elif t==4: items.append('r%d'%d[p]); p+=1
                    elif t==5: items.append('true' if d[p] else 'false'); p+=1
                    elif t==6: items.append('%.10g'%struct.unpack('<d',d[p:p+8])[0]); p+=8
                    elif t==7: items.append('%d'%struct.unpack('<i',d[p:p+4])[0]); p+=4
                    elif t==8:
                        i=d[p]; p+=1; items.append('"%s"'%(pool[i] if i<len(pool) else 'C%d?'%i))
                    elif t==9:
                        i=struct.unpack('<H',d[p:p+2])[0]; p+=2; items.append('"%s"'%(pool[i] if i<len(pool) else 'C%d?'%i))
                    else: items.append('?t%d'%t); break
                p=end; a=' '.join(items)
            elif op in (0x99,0x9D):
                a='+%d -> %d'%(struct.unpack('<h',d[p:p+2])[0], p+2+struct.unpack('<h',d[p:p+2])[0]); p+=2
            elif op==0x88:
                cnt=struct.unpack('<H',d[p:p+2])[0]; p+=2
                for _ in range(cnt):
                    s=d[p:].split(b'\0',1)[0]; p+=len(s)+1; pool.append(s.decode('latin1'))
                a='%d strings'%cnt
            elif op in (0x8E,0x9B):
                if op==0x8E:
                    fname=d[p:].split(b'\0',1)[0]; p+=len(fname)+1
                    np_=struct.unpack('<H',d[p:p+2])[0]; p+=2
                    regs=d[p]; p+=1; flags=struct.unpack('<H',d[p:p+2])[0]; p+=2
                    decl=[]
                    if flags&0x100:
                        l=struct.unpack('<H',d[p:p+2])[0]; p+=2
                        for _ in range(l):
                            r=d[p]; t=d[p+1]; p+=2
                            decl.append({1:'%d=_parent'%r,2:'%d=_root'%r,3:'%d=_global'%r,4:'%d=this'%r}.get(t,'%d'%r))
                    l=struct.unpack('<H',d[p:p+2])[0]; p+=2
                    body=d[p:p+l]; p+=l
                    hdr='function %s(%d) regs=%d pre=%s flags=0x%x len=%d'%(fname.decode('latin1'),np_,regs,','.join(decl),flags,l)
                else:
                    fname=d[p:].split(b'\0',1)[0]; p+=len(fname)+1
                    np_=struct.unpack('<H',d[p:p+2])[0]; p+=2
                    l=struct.unpack('<H',d[p:p+2])[0]; p+=2
                    body=d[p:p+l]; p+=l
                    hdr='function %s(%d) len=%d'%(fname.decode('latin1'),np_,l)
                out.append('  '*indent+'%04x: %s'%(base+start,hdr))
                if depth<4: parse(body,pool,indent+1,0,depth+1,out)
                continue
            elif op==0x9A:
                s=d[p:].split(b'\0',1)[0]; p+=len(s)+1
                s2=d[p:].split(b'\0',1)[0]; p+=len(s2)+1
                a='%r %r'%(s.decode('latin1'),s2.decode('latin1'))
            elif op in (0x8B,0x94,0x9E):
                s=d[p:].split(b'\0',1)[0]; p+=len(s)+1; a=repr(s.decode('latin1'))
            elif op==0x87:
                a='r%d'%d[p]; p+=1
            elif op==0x8C:
                a='%d'%struct.unpack('<I',d[p:p+4])[0]; p+=4
            elif op==0x9F:
                f=d[p]; p+=1; a='flags=%d'%f
                if f&2: a+=' frame=%d'%struct.unpack('<H',d[p:p+2])[0]; p+=2
            elif op==0xA0:
                a='frame=%d skip=%d'%(struct.unpack('<H',d[p:p+2])[0],d[p+2]); p+=3
        except Exception as e:
            a='ERR:%s'%e; p=len(d)
        out.append('  '*indent+'%04x: %-16s %s'%(base+start,nm or 'op%02x'%op,a))
        if op==0 and depth==0: break
    return out
