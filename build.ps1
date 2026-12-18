$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$fx=Join-Path $env:windir 'Microsoft.NET\Framework64\v4.0.30319'
New-Item -ItemType Directory -Force -Path bin,obj | Out-Null
$opts=@('/nologo','/optimize+','/codepage:65001','/resource:src\Pocket.xaml,Pocket.xaml','/r:System.Xaml.dll','/r:System.Management.dll',"/r:$fx\WPF\WindowsBase.dll","/r:$fx\WPF\PresentationCore.dll","/r:$fx\WPF\PresentationFramework.dll",'src\Profiles.cs','src\Pocket.cs')
& "$fx\csc.exe" /target:exe /out:obj\Check.exe /main:Check @opts src\Check.cs
if($LASTEXITCODE){throw 'Compile checks failed'}
& .\obj\Check.exe
if($LASTEXITCODE){throw 'Tests failed'}
& "$fx\csc.exe" /target:winexe /win32icon:obj\pocket.ico /out:bin\CodexPocket.exe @opts
if($LASTEXITCODE){throw 'Compile app failed'}
