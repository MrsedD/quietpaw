from test import *
import re
def build_cs():
 work=root.parent
 for p in ['','P']:
  for kind,src in [('Original',work/('QuietPaw-0.1.2-title'+p+'.cs')),('Optimized',work/'optimization-research'/('Optimized'+p+'.cs'))]:
   name=kind+p
   s=src.read_text(encoding='utf-8-sig')
   s=re.sub(r'static readonly string Settings = .*?;',r'static readonly string Settings = Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"TestProfile","settings.txt");',s)
   s=s.replace('SoundCeilingDesktop','QPBench').replace('QuietPawResearch','QPBench')
   s=s.replace('if(!exit && e.CloseReason==CloseReason.UserClosing)','if(!exit && false)')
   # allow the isolated runner to request a clean shutdown via thread message loop
   q=root/'scratch'/(name+'.cs');q.write_text(s,encoding='utf-8-sig')
   sp.run([r'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe','/nologo','/optimize+','/target:winexe','/out:'+str(q.with_suffix('.exe')),'/win32icon:'+str(root/'resources/cat.ico'),'/resource:'+str(root/'resources/cat.ico')+',SoundCeiling-Cat.ico',q,work/'SoundCeiling-Presets-0.1.1.cs',work/'SoundCeiling-Language.cs'],check=True)
def measure():
 assert u.SetThreadDesktop(HANDLE(h))
 with (root/'six.csv').open('w',newline='') as f:
  writer=csv.writer(f)
  writer.writerow(['build','mode','iteration','idle_ms','privateWS','WS','privateBytes','cpu_ms','handles','threads','GDI','USER','visible','fallback','exit'])
  for loop in range(3):
   kinds=['Original','Optimized','Native']
   for kind in kinds[loop:]+kinds[:loop]:
    for p in ['','P']:
     name=kind+p;native=kind=='Native'
     wd=root/'scratch'/('six'+name);wd.mkdir(exist_ok=True,parents=True);os.chdir(wd)
     assert not P('TestProfile').exists()
     file=wd/(name+'.exe')
     shutil.copy(root/'dist'/(p or 'Standard')/('QuietPaw-Native'+p+'.exe') if native else root/'scratch'/file.name,file)
     for mode in ['tray','panel']:
      def observe(pi):
       handle=HANDLE(pi.proc)
       assert u.WaitForInputIdle(handle,4000)==0
       t=round((time.monotonic()-t0)*1000,2)
       def cpu():
        times=(c.c_ulonglong*4)()
        assert k.GetProcessTimes(handle,*[c.byref(times,j*8) for j in range(4)])
        return times[2]+times[3]
       time.sleep(.17)
       wins=[]
       @c.WINFUNCTYPE(c.c_int,HANDLE,HANDLE)
       def find(w,_):
        pid=DWORD();u.GetWindowThreadProcessId(HANDLE(w),c.byref(pid))
        if pid.value==pi.pid:
         b=c.create_unicode_buffer(100);u.GetWindowTextW(HANDLE(w),b,100)
         if b.value.startswith('QuietPaw 0.1.2'):wins.append(HANDLE(w))
        return 1
       u.EnumDesktopWindows(HANDLE(h),find,0)
       fallback=bool(mode=='tray' and wins and u.IsWindowVisible(wins[0]))
       if fallback:u.PostMessageW(wins[0],273,1,0);time.sleep(.12)
       c0=cpu();time.sleep(.55);delta=(cpu()-c0)/10000
       buf=(c.c_ulonglong*65536)();assert k.K32QueryWorkingSet(handle,buf,c.sizeof(buf))
       priv=sum(4096 for x in buf[1:buf[0]+1] if not x&256)
       data=(c.c_ulonglong*10)();data[0]=80;assert k.K32GetProcessMemoryInfo(handle,data,80)
       handles=DWORD();k.GetProcessHandleCount(handle,c.byref(handles))
       snap=HANDLE(k.CreateToolhelp32Snapshot(4,0));entry=(DWORD*7)();entry[0]=28;ok=k.Thread32First(snap,entry);n=0
       while ok:
        if entry[3]==pi.pid:n+=1
        ok=k.Thread32Next(snap,entry)
       k.CloseHandle(snap)
       row.extend([name,mode,loop,t,priv,data[2],data[9],delta,handles.value,n,u.GetGuiResources(handle,0),u.GetGuiResources(handle,1),int(any(u.IsWindowVisible(w) for w in wins)),int(fallback)])
       if native and wins:u.PostMessageW(wins[0],273,41,0)
       else:u.PostThreadMessageW(pi.tid,18,0,0)
      remaining();row=[];t0=time.monotonic();code=run([file]+(['--tray'] if mode=='tray' else []),remaining,observe)
      print(row,code);writer.writerow(row+[code]);f.flush()
if __name__=='__main__':
 if 'build' in sys.argv:build_cs()
 else:
  try:measure()
  finally:ledger.write_text(str(used+time.monotonic()-start))
