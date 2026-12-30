"""Local Qennel timing build. Uses only the bundled HK 3.4 beta 30 source set."""
import hashlib, os, shutil, struct, subprocess, sys, tempfile, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent
COMPILERS = {'bfin-elf-gcc':'d5dc2bcfbee4e8b5a1161f0ec40a3c6c4f86b0ce842672e8a5cbee9cf4d171ed',
             'bfin-elf-ld':'84f426dfb5852301d4cf7a1aea1fbb942a0613538207909d4af088c85109ccd3'}

def compiler():
    home = Path.home()
    for tc in (home/'Library/Application Support/Qennel/toolchain',
               home/'Documents/Creative Lab/Teenage Engineering/OP-1/PLOC-RAIN/hundekraft-water/.toolchain'):
        binaries = tc/'bin'
        if all((binaries/name).is_file() and hashlib.sha256((binaries/name).read_bytes()).hexdigest()==digest
               for name,digest in COMPILERS.items()):
            return binaries
    raise ValueError('verified blackfin gcc 13.3 toolchain missing · check qennel/toolchain/bin')

def build(cancel,save,rename,dest):
    if not (400<=cancel<=save-100 and 1500<=save<=5000 and save+300<=rename<=8000):
        raise ValueError('invalid hold thresholds')
    env={'PATH':str(compiler())+':/usr/bin:/bin','TMPDIR':tempfile.gettempdir(),'LC_ALL':'C'}
    with tempfile.TemporaryDirectory() as tmp:
        kit=Path(tmp)/'kit'
        shutil.copytree(ROOT,kit)
        sdk=kit/'synth_sdk'
        if (sdk/'VERSION').read_text().strip()!='30': raise ValueError('wrong sdk')
        h=sdk/'plugins/gestures/save_hold.h'
        text=h.read_text()
        for key,value in [('ms>=delay/2',f'ms>={cancel}'),('SAVE_DELAY() 2000',f'SAVE_DELAY() {save}'),
                          ('SAVE_RENAME_AT_MS=3000',f'SAVE_RENAME_AT_MS={rename}')]:
            if text.count(key)!=1: raise ValueError('unknown hold header')
            text=text.replace(key,value)
        h.write_text(text)
        for folder in ['plugins/browser','plugins/fxpresets','pair/library']:
            name=Path(folder).name
            out=dest.resolve()/(name+'.knl')
            p=subprocess.run([sys.executable,'-IB',kit/'tools/kennel/pack.py',sdk/folder,'-o',out],
                             env=env,cwd=kit,capture_output=True,timeout=45)
            if p.returncode:
                raise ValueError(name+' build failed · '+(p.stderr+p.stdout).decode(errors='replace')[-350:])
            b=out.read_bytes()
            if (not 144<=len(b)<=1048576 or b[:4]!=b'KNPL' or b[20:36].split(b'\0')[0]!=name.encode()
                or struct.unpack_from('<II',b,8)!=(len(b),zlib.crc32(b[:12]+bytes(4)+b[16:]))):
                raise ValueError(name+' verification failed')

if __name__=='__main__':
    try:
        build(*map(int,sys.argv[1:4]),Path(sys.argv[4]))
    except Exception as error:
        sys.exit(str(error))
