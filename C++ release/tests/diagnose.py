from test import *
try:
 for p in ['','P']:
  name='QuietPaw-Native'+p
  wd=root/'scratch'/(name+'san')
  wd.mkdir(exist_ok=True,parents=True);os.chdir(wd)
  file=wd/'lab.exe'
  shutil.copy(root/'dist'/(p or 'Standard')/(name+'LabSan.exe'),file)
  shutil.copy(next(root.parent.glob('optimization-research/llvm-*/bin/libclang_rt.asan_dynamic-x86_64.dll')),wd)
  for dll in ['libc++.dll','libunwind.dll','libwinpthread-1.dll']:
   for dep in root.parent.glob('optimization-research/llvm-*/bin/'+dll):shutil.copy(dep,wd)
  remaining()
  code=run([file],remaining)
  print(name,code,P('result.txt').read_text() if P('result.txt').exists() else '-')
finally:ledger.write_text(str(used+time.monotonic()-start))
