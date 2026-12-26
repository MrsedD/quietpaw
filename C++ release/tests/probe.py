from test import *
try:
 for p in ['','P']:
  f=root/'dist'/(p or 'Standard')/('QuietPaw-Native'+p+'.exe')
  remaining()
  dest=root/'scratch'/('probe'+p+str(time.time_ns())+'.txt')
  first=run([f,'--probe',dest],remaining)
  second=run([f,'--probe',dest],remaining)
  invalid=run([f,'--invalid'],remaining)
  print(f.name,first,second,invalid,dest.read_text() if dest.exists() else 'missing')
  assert (first,second,invalid)==(0,3,2)
finally:ledger.write_text(str(used+time.monotonic()-start))
