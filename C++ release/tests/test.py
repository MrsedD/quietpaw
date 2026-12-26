from hidden import *
from pathlib import Path as P
from PIL import Image,ImageChops
import time,sys,csv,shutil
root=P(__file__).resolve().parents[1]
ledger=root/'seconds.txt'
start=time.monotonic()
used=float(ledger.read_text()) if ledger.exists() else 0
def remaining():
 n=295-used-(time.monotonic()-start)
 if n<1:raise TimeoutError()
 return min(12,n)
def test():
 for p in ['','P']:
  name='QuietPaw-Native'+p
  for lang in ['en','ru']:
   wd=root/'scratch'/(name+lang);wd.mkdir(exist_ok=True,parents=True);os.chdir(wd)
   remaining()
   src=root/'dist'/(p or 'Standard')
   file=wd/'lab.exe';shutil.copy(src/(name+'Lab.exe'),file)
   code=run([file]+(['--tray'] if lang=='ru' else []),remaining)
   print(name,lang,code,P('result.txt').read_text())
   for f in wd.glob('*.raw'):
    with f.open('rb') as b:
     dim=tuple(map(int,b.readline().split()));img=Image.frombytes('RGB',dim,b.read(),'raw','BGRX')
     img.save(f.with_suffix('.png'))
     ref=root.parent.parent/'outputs/optimization-research'/('original'+p+'-'+lang)/(f.stem+'.png')
     if ref.exists():
      a=Image.open(ref).convert('RGB')
      diff=ImageChops.difference(a,img);diff.save('diff-'+f.stem+'.png')
      print(f.stem,a.size,dim,sum(x!=(0,0,0) for x in diff.getdata()))
   ref=root.parent.parent/'outputs/optimization-research'/('trace-original'+p+'.csv')
   if ref.exists():
    a=list(csv.DictReader(ref.open()));b=list(csv.DictReader(open('trace.csv')))
    print(len(a),len(b),{k:max(abs(float(x[k])-float(y[k])) for x,y in zip(a,b)) for k in ['threshold','db','gain','output','writes']})
if __name__=='__main__':
 try:test()
 finally:ledger.write_text(str(used+time.monotonic()-start))
