"""Reflect SPIR-V uniform block sizes for SDL GPU's 4 KiB Vulkan binding range."""
import re,struct,argparse
from pathlib import Path

def block_sizes(data):
    if len(data)%4 or len(data)<20:raise ValueError('Invalid SPIR-V byte count')
    words=struct.unpack('<%dI'%(len(data)//4),data)
    if words[0]!=0x07230203:raise ValueError('Invalid SPIR-V magic')
    types={};constants={};stride={};offsets={};blocks=set();at=5
    while at<len(words):
        n,op=words[at]>>16,words[at]&65535
        if not n or at+n>len(words):raise ValueError('Truncated SPIR-V instruction')
        a=words[at+1:at+n];at+=n
        if op in (21,22,23,24,28,30):types[a[0]]=(op,a[1:])
        elif op==43:constants[a[1]]=a[2]
        elif op==71:
            if a[1]==2:blocks.add(a[0])
            elif a[1]==6:stride[a[0]]=a[2]
        elif op==72 and a[2]==35:offsets[(a[0],a[1])]=a[3]
    def size(t):
        op,a=types[t]
        if op in (21,22):return a[0]//8
        if op in (23,24):return size(a[0])*a[1]
        if op==28:return stride[t]*constants[a[1]]
        if op==30:return max((offsets[(t,i)]+size(m) for i,m in enumerate(a)),default=0)
        raise ValueError('Unsupported uniform type')
    return [size(t) for t in blocks]

def verify(data,label='shader',limit=4096):
    sizes=block_sizes(data)
    if any(s>limit for s in sizes):raise ValueError(f'{label}: uniform block {sizes} exceeds SDL Vulkan {limit}-byte range')
    return sizes

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('folder',nargs='?',type=Path,default=Path(__file__).resolve().parents[1]/'src/shaders');args=parser.parse_args()
    for p in sorted(args.folder.glob('ycc_*.spirv.h')):
        data=bytes(int(x,16) for x in re.findall(r'0x([0-9a-fA-F]{2})(?=[,\s])',p.read_text()))
        print(p.name,verify(data,p.name))
if __name__=='__main__':main()
