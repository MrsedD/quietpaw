import ctypes as c,subprocess as sp,os
from ctypes.wintypes import DWORD, HANDLE,LPWSTR,WORD
class Startup(c.Structure):
 _fields_=[('cb',DWORD),('reserved',LPWSTR),('desktop',LPWSTR),('title',LPWSTR),('values',DWORD*8),('show',WORD),('res',WORD),('buf',HANDLE),('std',HANDLE*3)]
class Info(c.Structure):
 _fields_=[('proc',HANDLE),('thread',HANDLE),('pid',DWORD),('tid',DWORD)]
k=c.windll.kernel32
desk='QPHidden'+str(os.getpid())
u=c.windll.user32
u.CreateDesktopW.restype=HANDLE
h=u.CreateDesktopW(desk,None,None,0,0x1ff,None)
assert h
def run(args,timeout,measure=None):
 s=Startup();s.cb=c.sizeof(s);s.desktop=desk;i=Info()
 assert k.CreateProcessW(None,c.create_unicode_buffer(sp.list2cmdline(args)),None,None,False,0x08000000,None,None,c.byref(s),c.byref(i)),k.GetLastError()
 k.CloseHandle(HANDLE(i.thread))
 try:
  if measure:measure(i)
  if k.WaitForSingleObject(HANDLE(i.proc),int(1000*timeout())):raise TimeoutError()
 finally:
  if k.WaitForSingleObject(HANDLE(i.proc),0):k.TerminateProcess(HANDLE(i.proc),1)
 code=DWORD();k.GetExitCodeProcess(HANDLE(i.proc),c.byref(code));k.CloseHandle(HANDLE(i.proc))
 return code.value
