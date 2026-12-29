"""Build the given gauges alone and compare every annotated function and global with retail.

usage: python -I scripts/analysis/check_gauges.py P47D [altimeter attitude ...]
Without gauges, all gauges of the module are built.
"""
import os,re,shutil,struct,subprocess,sys
from pathlib import Path
import pefile,capstone
ROOT=Path(__file__).resolve().parents[2]
MODULE=sys.argv[1];MAK=dict(re.findall(r'^(\w+)=(.+)$',(ROOT/f'scripts/build/{MODULE}.mak').read_text(),re.M))
IMAGE=MAK['IMAGE'];B=int(MAK['BASE'],0);GAUGES=ROOT/'src/gauges';SRC=GAUGES/Path(IMAGE).stem
names=sys.argv[2:] or [p.stem for p in (SRC/'gauges').glob('*.c')]
out=ROOT/'build/check_gauges'/MODULE/('_'.join(names)[:60]);shutil.rmtree(out,ignore_errors=True)
shutil.copytree(SRC,out/'src/module');shutil.copytree(GAUGES/'common',out/'src/common')
main=out/f'src/module/{MODULE}.c';s=main.read_text()
s=re.sub(r'#include "gauges/(\w+)\.c"\n',lambda m:m[0] if m[1] in names else '',s)
s=re.sub(r'        &(\w+)_gauge,\n',lambda m:m[0] if m[1] in names else '',s);main.write_text(s)
(out/'t.cmd').write_text(f"""@echo off
call "{ROOT/'scripts/build/environment.cmd'}"
cl /nologo /W3 /Gz /O2 /Ob1 /MD /Z7 /I"{ROOT/'include'}" /Isrc\\module /c /Fomodule.obj src\\module\\{MODULE}.c || exit /b 1
cl /nologo /W3 /Gz /O2 /Ob1 /MD /Z7 /I"{ROOT/'include'}" /Isrc\\module /c src\\module\\imports.c || exit /b 1
link /nologo /machine:i386 /subsystem:windows,4.0 /incremental:no /opt:ref /dll /entry:DllMain@12 /base:{B:#x} /map:t.map /out:t.gau module.obj imports.obj msvcrt.lib kernel32.lib
""",newline='\r\n')
r=subprocess.run(['cmd','/c',str(out/'t.cmd')],cwd=out,capture_output=True,text=True,errors='replace')
if r.returncode: sys.exit(r.stdout+r.stderr)
print('\n'.join(l for l in r.stdout.splitlines() if 'warning' in l))
class Img:
    def __init__(s,f):
        p=pefile.PE(f);s.D=p.get_memory_mapped_image()+b'\0'*0x1000
        s.rel={x.rva+B for b in p.DIRECTORY_ENTRY_BASERELOC for x in b.entries if x.type==3}
        s.imp={i.address:i.name.decode() for d in p.DIRECTORY_ENTRY_IMPORT for i in d.imports}
        x=[t for t in p.sections if t.Name.startswith(b'.rdata')][0];s.ro=(B+x.VirtualAddress,B+x.VirtualAddress+x.Misc_VirtualSize)
    def get(s,a,n): return s.D[a-B:a-B+n]
    def u(s,a): return struct.unpack('<I',s.get(a,4))[0]
R=Img(str(ROOT/'original/Combat Flight Simulator/gauges'/IMAGE));O=Img(str(out/'t.gau'))
sym={}
for l in (out/'t.map').read_text().splitlines():
    m=re.match(r'\s*\d{4}:[0-9a-f]{8}\s+_(\w+)(?:@\d+)?\s+([0-9a-f]{8})',l)
    if m: sym[m[1]]=int(m[2],16)
pairs=[]
for f in sorted((out/'src').rglob('*.c')):
    for m in re.finditer(r'// (FUNCTION|GLOBAL): '+MODULE+r' 0x([0-9a-f]+)\n(?:// .*\n)*((?:.|\n)*?)[{;\n](?=)',f.read_text()):
        if f.parent.name=='gauges' and f.stem not in names: continue
        d=m[3]
        n=re.search(r'(?:MAKE_\w+|MOUSE_BEGIN)\((\w+)',d) or (re.search(r'GAUGE_HEADER\(',d) and re.match(r'()',d)) or re.search(r'(\w+)\s*(?:\[\w*\])?\s*(?:\(|=|$)',d.strip())
        n=n[1] or f.stem+'_gauge'
        pairs.append((m[1],int(m[2],16),n,f.name))
back={a:sym.get(n) for _,a,n,_ in pairs}
def same(rv,ov):
    if rv in R.imp or ov in O.imp: return R.imp.get(rv)==O.imp.get(ov)
    if R.ro[0]<=rv<R.ro[1] and O.ro[0]<=ov<O.ro[1]: return R.get(rv,8)==O.get(ov,8)
    # Pointers into annotated objects (also behind their start).
    c=[a for a in back if a<=rv and back[a]]
    if c:
        a=max(c); 
        if rv-a<0x200 and ov-back[a]==rv-a: return True
    x,y=R.get(rv,40).split(b'\0')[0],O.get(ov,40).split(b'\0')[0]
    return len(x)>2 and x==y
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def code(I,a):
    o=[]
    for i in md.disasm(I.get(a,0x400),a):
        if i.mnemonic in('nop','int3'):break
        o.append(i)
    return o
bad=0;order=sorted(n for n in sym.values())
for k,a,n,f in sorted(pairs,key=lambda p:p[1]):
    if n not in sym: print('MISSING',hex(a),n,f);bad+=1;continue
    o=sym[n]
    if k=='FUNCTION':
        x,y=code(R,a),code(O,o);t=[]
        for i,j in zip(x,y):
            ok=i.mnemonic==j.mnemonic and i.size==j.size
            # Equal bytes can still address different constants.
            rp=[q for q in range(i.size-3) if i.address+q in R.rel]
            if ok and (rp or i.bytes!=j.bytes):
                if rp: q=rp[0];ok=i.bytes[:q]==j.bytes[:q] and j.address+q in O.rel and same(R.u(i.address+q),O.u(j.address+q))
                else: ok=i.mnemonic=='call' and i.bytes[0]==0xe8
            if not ok:t.append(f'   {hex(i.address)} {i.mnemonic} {i.op_str}   | ours {j.mnemonic} {j.op_str}')
        ok=not t and len(x)==len(y)
        print('OK  ' if ok else 'DIFF',k,hex(a),n,f'{len(x)} vs {len(y)} instructions');bad+=not ok
        if t: print('\n'.join(t[:25]))
    else:
        nxt=min([v for v in order if v>o] or [o+4]);size=min(nxt-o,0x400);t=[];q=0
        ends=[p for _,p,_,_ in pairs if p>a]
        while q<size:
            if a+q in R.rel or o+q in O.rel:
                if not(a+q in R.rel and o+q in O.rel and same(R.u(a+q),O.u(o+q))): t.append(q)
                q+=4;continue
            if R.get(a+q,4)!=O.get(o+q,4) and size-q>=4: t.append(q)
            q+=4
        print('OK  ' if not t else 'DIFF',k,hex(a),n,f'{size} bytes',[f'+{q:#x}: retail {R.u(a+q):#x} ours {O.u(o+q):#x}' for q in t[:8]] if t else '');bad+=bool(t)
print('differences:',bad)
