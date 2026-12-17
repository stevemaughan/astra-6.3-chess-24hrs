param([int]$Seconds=540,[string]$Exe='final/Astra63chess24hrs.exe')
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$p=New-Object System.Diagnostics.Process
$p.StartInfo.FileName=(Resolve-Path -LiteralPath $Exe).Path
$p.StartInfo.UseShellExecute=$false
$p.StartInfo.CreateNoWindow=$true
$p.StartInfo.RedirectStandardInput=$true
$p.StartInfo.RedirectStandardOutput=$true
$p.StartInfo.EnvironmentVariables["PATH"]="$env:SystemRoot\System32;$env:SystemRoot"
try{
    [void]$p.Start()
    $p.StandardInput.AutoFlush=$true
    $p.StandardInput.WriteLine('uci')
    $p.StandardInput.WriteLine('setoption name Hash value 256')
    $p.StandardInput.WriteLine('ucinewgame')
    $p.StandardInput.WriteLine('isready')
    do{
        $r=$p.StandardOutput.ReadLineAsync()
        if(!$r.Wait(3000) -or $null -eq $r.Result){throw 'Failed to initialize'}
    }while($r.Result -ne 'readyok')
    $p.StandardInput.WriteLine('position startpos moves e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6')
    Get-Date -Format o
    $p.StandardInput.WriteLine('go infinite')
    $timer=[Diagnostics.Stopwatch]::StartNew()
    $ping=[Diagnostics.Stopwatch]::StartNew()
    $count=0
    $last=''
    do{
        $ms=[int][Math]::Max(1,[Math]::Min(15000,$Seconds*1000.0-$timer.Elapsed.TotalMilliseconds))
        Start-Sleep -Milliseconds $ms
        $ping.Restart()
        $p.StandardInput.WriteLine('isready')
        do{
            $r=$p.StandardOutput.ReadLineAsync()
            if(!$r.Wait(2000) -or $null -eq $r.Result){throw 'No response to isready'}
            $line=$r.Result
            if($line.StartsWith('bestmove ')){throw 'Search finished without stop'}
            if($line.StartsWith('info depth ')){$last=$line}
        }while($line -ne 'readyok')
        $count++
        if(!$last){throw 'No search information'}
        if(($count%4) -eq 0){"$count pings, $([int]$timer.Elapsed.TotalSeconds) s, $last"}
    }while($timer.Elapsed.TotalSeconds -lt $Seconds)
    $ping.Restart()
    $p.StandardInput.WriteLine('stop')
    do{
        $r=$p.StandardOutput.ReadLineAsync()
        if(!$r.Wait(2000) -or $null -eq $r.Result){throw 'No bestmove'}
    }while(!$r.Result.StartsWith('bestmove '))
    $ping.Stop()
    "$count successful pings, $($timer.Elapsed.TotalSeconds) s, $($r.Result), stop $($ping.Elapsed.TotalMilliseconds) ms"
    $p.StandardInput.WriteLine('quit')
    if(!$p.WaitForExit(1000) -or $p.ExitCode -ne 0){throw 'Failed quit'}
    Get-Date -Format o
} finally {
    if(!$p.HasExited){$p.Kill()}
    $p.Dispose()
}
