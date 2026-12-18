$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
New-Item -ItemType Directory -Force -Path dist,obj | Out-Null
$version=(Get-Item bin\CodexPocket.exe).VersionInfo.ProductVersion
if($version -notmatch '^\d+\.\d+\.\d+$'){throw 'Invalid file version'}
$filename="CodexPocket-v$version-win-x64.zip"
$zip=Join-Path (Resolve-Path dist) $filename
$stamp=[guid]::NewGuid().ToString('N')
$stage=Join-Path (Resolve-Path obj) "package-$stamp"
$check=Join-Path (Resolve-Path obj) "提取 校验-$stamp"
New-Item -ItemType Directory -Path $stage | Out-Null
Copy-Item -LiteralPath 'bin\CodexPocket.exe','docs\使用说明.txt' -Destination $stage
$hash=(Get-FileHash bin\CodexPocket.exe).Hash.ToLowerInvariant()
"$hash  CodexPocket.exe" | Set-Content -Encoding ascii -LiteralPath (Join-Path $stage 'SHA256.txt')
Compress-Archive -Path "$stage\*" -DestinationPath $zip -Force
Expand-Archive -LiteralPath $zip -DestinationPath $check
$names=(Get-ChildItem -LiteralPath $check -Force).Name
if(Compare-Object -ReferenceObject @('CodexPocket.exe','使用说明.txt','SHA256.txt') -DifferenceObject $names){throw 'Unexpected package contents'}
$exe=Join-Path $check 'CodexPocket.exe'
if((Get-FileHash $exe).Hash -ne $hash){throw 'Program checksum mismatch'}
if(Get-Process CodexPocket -ErrorAction SilentlyContinue){throw 'Close the pocket launcher to run smoke test'}
$p=Start-Process -FilePath $exe -WorkingDirectory $check -PassThru -WindowStyle Normal
try {
    if(!$p.WaitForInputIdle(8000)){throw 'Launch timeout'}
    Start-Sleep -Milliseconds 1400
    $p.Refresh()
    if(!$p.MainWindowHandle.ToInt64() -or !$p.Responding){throw 'No responsive window'}
    $second=Start-Process -FilePath $exe -WorkingDirectory $check -PassThru -WindowStyle Normal
    if(!$second.WaitForExit(4000) -or $p.HasExited){throw 'Single instance test failed'}
    $second.Dispose()
} finally {
    if(!$p.HasExited){$null=$p.CloseMainWindow();if(!$p.WaitForExit(3000)){throw 'Close timeout'}}
    $p.Dispose()
}
$sha=(Get-FileHash $zip).Hash.ToLowerInvariant()
"$sha  $filename" | Set-Content -LiteralPath "$zip.sha256" -Encoding ascii
Write-Output "PASS extracted program, duplicate launch, close, checksums"
Write-Output "$sha  $filename"
