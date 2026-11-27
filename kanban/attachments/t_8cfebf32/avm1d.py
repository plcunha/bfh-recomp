import struct,sys
D=open('/tmp/mainMenu_west.swf','rb').read()
NAMES={0x00:'End',0x04:'NextFrame',0x06:'Play',0x07:'Stop',0x08:'ToggleQuality',0x09:'StopSounds',0x0A:'Add',0x0B:'Subtract',0x0C:'Multiply',0x0D:'Divide',0x0E:'Equals',0x0F:'Less',0x10:'And',0x11:'Or',0x12:'Not',0x13:'StringEquals',0x14:'StringLength',0x15:'StringExtract',0x17:'Pop',0x18:'ToInteger',0x1C:'GetVariable',0x1D:'SetVariable',0x20:'SetTarget2',0x21:'StringAdd',0x22:'GetProperty',0x23:'SetProperty',0x24:'CloneSprite',0x25:'RemoveSprite',0x26:'Trace',0x27:'StartDrag',0x28:'EndDrag',0x29:'StringLess',0x2A:'Throw',0x2B:'CastOp',0x2C:'ImplementsOp',0x30:'RandomNumber',0x31:'MBStringLength',0x32:'CharToAscii',0x33:'AsciiToChar',0x34:'GetTime',0x35:'MBStringExtract',0x36:'MBCharToAscii',0x37:'MBAsciiToChar',0x3A:'Delete',0x3B:'Delete2',0x3C:'DefineLocal',0x3D:'CallFunction',0x3E:'Return',0x3F:'Modulo',0x40:'NewObject',0x41:'DefineLocal2',0x42:'InitArray',0x43:'InitObject',0x44:'TypeOf',0x45:'TargetPath',0x46:'Enumerate',0x47:'Add2',0x48:'Less2',0x49:'Equals2',0x4A:'ToNumber',0x4B:'ToString',0x4C:'PushDuplicate',0x4D:'StackSwap',0x4E:'GetMember',0x4F:'SetMember',0x50:'Increment',0x51:'Decrement',0x52:'CallMethod',0x53:'NewMethod',0x54:'InstanceOf',0x55:'Enumerate2',0x60:'BitAnd',0x61:'BitOr',0x62:'BitXor',0x63:'BitLShift',0x64:'BitRShift',0x65:'BitURShift',0x66:'StrictEquals',0x67:'Greater',0x68:'StringGreater',0x69:'Extends',0x87:'StoreRegister',0x88:'ConstantPool',0x8A:'Throw2',0x8B:'SetTarget',0x8C:'GotoFrame',0x8E:'DefineFunction2',0x94:'With',0x96:'Push',0x99:'Jump',0x9A:'GetURL',0x9B:'DefineFunction',0x9D:'If',0x9E:'Call',0x9F:'GotoFrame2',0xA0:'WaitForFrame'}
NOARG=set([0x04,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10,0x11,0x12,0x13,0x14,0x15,0x17,0x18,0x1C,0x1D,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x3A,0x3B,0x3C,0x3E,0x3D,0x3F,0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x4B,0x4C,0x4D,0x4E,0x4F,0x50,0x51,0x52,0x53,0x54,0x55,0x9E,0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x8A])

def rd_push(d,p,end,pool):
    items=[]
    while p<end:
        t=d[p]; p+=1
        if t==0:
            s=d[p:].split(b'\0',1)[0]; p+=len(s)+1; items.append(repr(s.decode('latin1')))
        elif t==1: items.append('%g'%struct.unpack('<f',d[p:p+4])[0]); p+=4
        elif t==2: items.append('null')
        elif t==3: items.append('undefined')
        elif t==4: items.append('r%d'%d[p]); p+=1
        elif t==5: items.append('true' if d[p] else 'false'); p+=1
        elif t==6: items.append('%g'%struct.unpack('<d',d[p:p+8])[0]); p+=8
        elif t==7: items.append('%d'%struct.unpack('<i',d[p:p+4])[0]); p+=4
        elif t==8:
            i=d[p]; p+=1; items.append('"%s"'%(pool[i] if i<len(pool) else 'C%d?'%i))
        elif t==9:
            i=struct.unpack('<H',d[p:p+2])[0]; p+=2; items.append('"%s"'%(pool[i] if i<len(pool) else 'C%d?'%i))
        else: items.append('?t%d'%t); break
    return items

def decode(d,p,pool):
    """-> (nextp, text, targets, kind)"""
    op=d[p]; p+=1; arg=''; tgt=[]; kind=''
    if op==0x96:
        ln=struct.unpack('<H',d[p:p+2])[0]; p+=2
        a=rd_push(d,p,p+ln,pool); p+=ln; arg=' '.join(a)
    elif op==0x88:
        ln=struct.unpack('<H',d[p:p+2])[0]; p+=2; end=p+ln
        cnt=struct.unpack('<H',d[p:p+2])[0]; p+=2
        for _ in range(cnt):
            s=d[p:end].split(b'\0',1)[0]; p+=len(s)+1; pool.append(s.decode('latin1'))
        p=end; arg='+%d strings'%(cnt)
    elif op in (0x8E,0x9B):
        # medido: 0x8E/0x9B + UI16 (bytes do CABECALHO, inclui o codeSize)
        # + name + nparams + [regs/flags/decls] + codeSize + code (fora do len)
        ln=struct.unpack('<H',d[p:p+2])[0]; p+=2
        hend=p+ln
        nm=d[p:hend].split(b'\0',1)[0]; p+=len(nm)+1
        np_=struct.unpack('<H',d[p:p+2])[0]; p+=2
        if op==0x8E:
            regs=d[p]; p+=1
            flags=struct.unpack('<H',d[p:p+2])[0]; p+=2
            # medido neste compilador: o bloco de declaracoes de parametros
            # existe sempre que np>0 (o bit 0x100 do flags NAO e' usado)
            for _ in range(np_):
                p+=1; s=d[p:hend].split(b'\0',1)[0]; p+=len(s)+1
            clen=struct.unpack('<H',d[p:p+2])[0]; p+=2
            arg='%s(%d) regs=%d flags=0x%x code=%d'%(nm.decode('latin1'),np_,regs,flags,clen)
        else:
            clen=struct.unpack('<H',d[p:p+2])[0]; p+=2
            arg='%s(%d) code=%d'%(nm.decode('latin1'),np_,clen)
        kind='func'; tgt=[('sub',d[p:p+clen])]; p+=clen
    elif op in (0x99,0x9D):
        off=struct.unpack('<H',d[p:p+2])[0]; p+=2
        target=p+off; arg='->%d'%target
        tgt=[target] if op==0x99 else [target]
    elif op==0x94:
        ln=struct.unpack('<H',d[p:p+2])[0]; p+=2; arg='len=%d'%ln
        tgt=[('sub',d[p:p+ln])]; p+=ln; kind='with'
    elif op==0x9A:
        s=d[p:].split(b'\0',1)[0]; p+=len(s)+1; s2=d[p:].split(b'\0',1)[0]; p+=len(s2)+1
        arg='%r %r'%(s.decode('latin1'),s2.decode('latin1'))
    elif op in (0x8B,):
        s=d[p:].split(b'\0',1)[0]; p+=len(s)+1; arg=repr(s.decode('latin1'))
    elif op==0x87: arg='r%d'%struct.unpack('<H',d[p:p+2])[0]; p+=2
    elif op==0x8C: arg='frame=%d'%struct.unpack('<I',d[p:p+4])[0]; p+=4
    elif op==0x9F:
        f=d[p]; p+=1; arg='flags=%d'%f
        if f&2: arg+=' frame=%d'%struct.unpack('<H',d[p:p+2])[0]; p+=2
    elif op==0xA0: arg='frame=%d skip=%d'%(struct.unpack('<H',d[p:p+2])[0],d[p+2]); p+=3
    elif op in NOARG: pass
    else:
        arg='?DESYNC?'; kind='bad'; p=len(d)
    return p,arg,tgt,kind

def walk(d,pool,base=0,indent=0,out=None,depth=0,limit=20000):
    if out is None: out=[]
    work=[0]; seen=set(); n=0
    while work and n<limit:
        p=work.pop()
        if p in seen or p>=len(d): continue
        seen.add(p); n+=1
        start=p
        try:
            np_,arg,tgt,kind=decode(d,p,pool)
        except Exception as e:
            out.append('  '*indent+'%04x: ERR %s'%(base+start,e)); break
        out.append('  '*indent+'%04x: %-16s %s'%(base+start,NAMES.get(d[start],'op%02x'%d[start]),arg))
        if kind=='func':
            sub=tgt[0][1]
            if depth<6:
                for l in walk(sub,pool,0,indent+1,[],depth+1): out.append(l)
            work.append(np_); continue
        if kind=='with':
            sub=tgt[0][1]
            if depth<6:
                for l in walk(sub,pool,0,indent+1,[],depth+1): out.append(l)
            work.append(np_); continue
        if d[start]==0x00: continue
        if d[start]==0x99:
            work.append(tgt[0]); continue
        if d[start]==0x9D:
            # If: dois caminhos
            work.append(np_); work.append(tgt[0]); continue
        work.append(np_)
    return out

if __name__=='__main__':
    off=int(sys.argv[1],0); ln=int(sys.argv[2],0)
    print('\n'.join(walk(D[off:off+ln],[])))
