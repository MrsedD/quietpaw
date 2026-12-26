param([switch]$San,[switch]$Lab,[string]$Bin,[string]$Out="$PSScriptRoot\dist")
$ErrorActionPreference='Stop'
if(!$Bin){$Bin=(Get-Item "$PSScriptRoot\..\optimization-research\llvm-*\bin").FullName}
Push-Location $PSScriptRoot
try{
New-Item -ItemType Directory -Force "$Out/Standard","$Out/P"|Out-Null
& "$Bin/windres.exe" resources/app.rc -O coff -o icon.obj
if($LASTEXITCODE){throw 'resource'}
foreach($i in 0,1){
 $file=@("$Out/Standard/QuietPaw-Native.exe","$Out/P/QuietPaw-NativeP.exe")[$i]
 $extra=@();if($Lab){$extra=@("-DLAB");$file=$file.Replace(".exe","Lab.exe")}; if($San){$extra+=@("-fsanitize=address,undefined","-fno-sanitize-recover=all");$file=$file.Replace(".exe","San.exe")}; & "$Bin/clang++.exe" @extra -std=c++20 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow '-Wformat=2' -fstack-protector-strong -static -municode -mwindows -DUNICODE -D_UNICODE "-DPERSONAL=$i" -Iinclude src/main.cpp icon.obj -lcomctl32 -lole32 -luuid -lgdi32 -lshell32 -ladvapi32 '-Wl,--dynamicbase,--nxcompat,--high-entropy-va' -o $file
 if($LASTEXITCODE){throw 'compile'}
}
}finally{Pop-Location}
