param([string]$Exe='final/Astra63chess24hrs.exe')
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$p=New-Object System.Diagnostics.Process
$p.StartInfo.FileName=(Resolve-Path -LiteralPath $Exe).Path
$p.StartInfo.UseShellExecute=$false
$p.StartInfo.CreateNoWindow=$true
$p.StartInfo.RedirectStandardInput=$true
$p.StartInfo.RedirectStandardOutput=$true
$p.StartInfo.EnvironmentVariables["PATH"]="$env:SystemRoot\System32;$env:SystemRoot"
function Send-EngineLine([string]$line) { $p.StandardInput.WriteLine($line);$p.StandardInput.Flush() }
function Read-EngineLine([string]$pattern,[int]$ms=5000) {
    $watch=[Diagnostics.Stopwatch]::StartNew()
    do {
        $task=$p.StandardOutput.ReadLineAsync()
        if (!$task.Wait([Math]::Max([long]1,([long]$ms-$watch.ElapsedMilliseconds)))){throw "Timeout waiting for $pattern"}
        $line=$task.Result
        if ($null -eq $line){throw "Unexpected engine exit waiting for $pattern"}
        if ($line -match $pattern){return $line}
        if ($line -match '^bestmove'){throw "Unexpected $line waiting for $pattern"}
    } while ($watch.ElapsedMilliseconds -lt $ms)
    throw "Timeout waiting for $pattern"
}
try{
    [void]$p.Start()
    Send-EngineLine 'uci'
    Read-EngineLine '^id name Astra 6\.3 chess 24hrs$'
    Read-EngineLine '^id author Astra 6\.3$'
    Read-EngineLine '^uciok'
    Send-EngineLine 'setoption name Hash value 256'
    Send-EngineLine 'ucinewgame'
    Send-EngineLine 'isready'
    Read-EngineLine '^readyok'
    Send-EngineLine 'invalid input'
    Send-EngineLine 'position startpos moves e2e4 e7e5'
    Send-EngineLine 'go depth 10'
    Read-EngineLine '^info depth 10 .* score cp -?[0-9]+ nodes [0-9]+ nps [0-9]+ time [0-9]+ pv '
    Read-EngineLine '^bestmove [a-h][1-8][a-h][1-8]'
    Send-EngineLine 'position startpos'
    Send-EngineLine 'go infinite'
    Read-EngineLine '^info depth 7 '
    Send-EngineLine 'isready'
    Read-EngineLine '^readyok' 1000
    $timer=[Diagnostics.Stopwatch]::StartNew()
    Send-EngineLine 'stop'
    Read-EngineLine '^bestmove [a-h]' 1000
    "stop latency $($timer.Elapsed.TotalMilliseconds) ms"
    Send-EngineLine 'position fen 7k/8/5KQ1/8/8/8/8/8 w - - 0 1'
    Send-EngineLine 'go depth 3'
    Read-EngineLine '^info depth 3 .* score mate 1 '
    Read-EngineLine '^bestmove g6g7$'
    foreach($fen in @('7k/6Q1/5K2/8/8/8/8/8 b - - 100 1','7k/5K2/6Q1/8/8/8/8/8 b - - 0 1')){
        Send-EngineLine "position fen $fen"
        Send-EngineLine 'go movetime 50'
        Read-EngineLine '^bestmove 0000$'
    }
    Send-EngineLine 'position startpos'
    Send-EngineLine 'go wtime 0 btime 1'
    Read-EngineLine '^bestmove [a-h]' 1000
    Send-EngineLine 'go movetime 100'
    Read-EngineLine '^bestmove [a-h]' 1000
    Send-EngineLine 'go infinite'
    Read-EngineLine '^info depth 4 '
    Send-EngineLine 'quit'
    Read-EngineLine '^bestmove [a-h]' 1000
    if (!$p.WaitForExit(1000) -or $p.ExitCode -ne 0){throw 'Failed quit'}
    'UCI checks passed'
} finally {
    if(!$p.HasExited){$p.Kill()}
    $p.Dispose()
}
