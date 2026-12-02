"""Package the native Android snapshot without game data, local state or toolchains."""
from pathlib import Path
import argparse, hashlib, json, zipfile
parser=argparse.ArgumentParser()
parser.add_argument('--sdl',type=Path,required=True)
parser.add_argument('--output',type=Path,required=True)
args=parser.parse_args(); root=Path(__file__).resolve().parents[1]
blocked={'.git','.gradle','.cxx','build','build-android','build-native','__pycache__','node_modules'}
files={}
def add(directory,prefix):
    for path in directory.rglob('*'):
        rel=path.relative_to(directory)
        if not path.is_file() or any(part in blocked for part in rel.parts): continue
        if path.suffix.lower() in {'.apk','.so','.dll','.exe','.o','.obj','.a','.lib','.mdf','.mds','.iso','.bin','.t3kpack','.native-state','.keystore','.jks','.pyc'}: continue
        if path.name=='local.properties': continue
        files[(Path(prefix)/rel).as_posix()]=path
for name in ['src','tests','tools','docs','cmake','android','res']:
    add(root/name,name)
for name in ['libogg-1.3.5','libvorbis-1.3.7','openminotaur_widgets']:
    add(root/'third_party'/name,'third_party/'+name)
add(args.sdl,'third_party/SDL')
for name in ['CMakeLists.txt','README.md','CREDITS.md','.gitignore']:
    files[name]=root/name
manifest={name:hashlib.sha256(path.read_bytes()).hexdigest() for name,path in sorted(files.items())}
args.output.parent.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(args.output,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for name,path in sorted(files.items()): z.write(path,'Tempest3000-Android-Source/'+name)
    z.writestr('Tempest3000-Android-Source/SOURCE-MANIFEST.json',json.dumps(manifest,indent=2)+'\n')
    z.writestr('Tempest3000-Android-Source/BUILD-ANDROID.txt',(root/'docs/T3K-ANDROID-BETA-SOURCE.md').read_text())
with zipfile.ZipFile(args.output) as z: assert z.testzip() is None
print(f'{len(files)} source files; {args.output.stat().st_size} bytes; SHA256 {hashlib.sha256(args.output.read_bytes()).hexdigest()}')
