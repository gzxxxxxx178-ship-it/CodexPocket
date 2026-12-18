param([string]$File='bin\CodexPocket.exe',[int]$Count=3)
$ErrorActionPreference='Stop'
$filePath=(Resolve-Path $File).Path
if(Get-Process CodexPocket -ErrorAction SilentlyContinue){throw 'Close the pocket launcher before measuring.'}
foreach($i in 1..$Count) {
    $p=Start-Process -FilePath $filePath -WindowStyle Normal -PassThru
    try{
        if(!$p.WaitForInputIdle(8000)){throw 'No UI'}
        Start-Sleep -Milliseconds 4000
        $p.Refresh()
        if (!$p.Responding -or !$p.MainWindowHandle.ToInt64()) {throw 'No responsive window'}
        [pscustomobject]@{Run=$i;WorkingSetMiB=[math]::Round($p.WorkingSet64/1MB,2);PrivateMiB=[math]::Round($p.PrivateMemorySize64/1MB,2);PeakMiB=[math]::Round($p.PeakWorkingSet64/1MB,2);CPUms=$p.TotalProcessorTime.TotalMilliseconds}
    } finally{
        if(!$p.HasExited) { $null=$p.CloseMainWindow(); if(!$p.WaitForExit(3000)){throw 'Close timed out'} }
        $p.Dispose()
    }
}
