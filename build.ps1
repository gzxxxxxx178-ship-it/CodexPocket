param([string]$Zig='zig')
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
New-Item -ItemType Directory -Force -Path bin,obj | Out-Null
if($Zig -eq 'zig' -and (Test-Path -LiteralPath 'obj\zig-x86_64-windows-0.14.1\zig.exe')) {
    $Zig=(Resolve-Path 'obj\zig-x86_64-windows-0.14.1\zig.exe').Path
}
function Invoke-Compiler {
    & $Zig @args
    if($LASTEXITCODE -ne 0){throw 'Build failed'}
}
$flags=@('cc','-target','x86_64-windows-gnu','-Os','-s','-DUNICODE','-D_UNICODE',
    '-fno-exceptions','-fno-rtti','-luser32','-lgdi32','-lgdiplus','-lshell32',
    '-lole32','-loleaut32','-lwbemuuid','-luuid','-ldwmapi')
Invoke-Compiler rc /fo obj/app.res src/app.rc
Invoke-Compiler @flags src/test.cpp obj/app.res -o obj/test.exe
& .\obj\test.exe
if($LASTEXITCODE -ne 0){throw 'Validation failed'}
Invoke-Compiler @flags src/main.cpp obj/app.res '-Wl,--subsystem,windows' -o obj/CodexPocket.exe
if(Get-Process CodexPocket -ErrorAction SilentlyContinue){throw 'Close the pocket launcher before installing the build.'}
Copy-Item -LiteralPath obj\CodexPocket.exe -Destination bin\CodexPocket.exe -Force
Get-Item bin\CodexPocket.exe | Select-Object Name,Length
