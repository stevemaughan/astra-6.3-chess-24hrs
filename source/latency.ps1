param([string]$Exe='final/Astra63chess24hrs.exe',[int]$Iterations=100)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$p=New-Object System.Diagnostics.Process
$p.StartInfo.FileName=(Resolve-Path -LiteralPath $Exe).Path
$p.StartInfo.UseShellExecute=$false
$p.StartInfo.CreateNoWindow=$true
$p.StartInfo.RedirectStandardInput=$true
$p.StartInfo.RedirectStandardOutput=$true
$p.StartInfo.EnvironmentVariables["PATH"]="$env:SystemRoot\System32;$env:SystemRoot"
$times=@()
$watch=New-Object System.Diagnostics.Stopwatch
try{
    [void]$p.Start()
    $p.StandardInput.AutoFlush=$true
    $p.StandardInput.WriteLine("uci")
    $p.StandardInput.WriteLine("setoption name Hash value 256")
    $p.StandardInput.WriteLine("isready")
    for($i=0;$i -lt $Iterations+4;$i++){
        $p.StandardInput.WriteLine("position startpos")
        $p.StandardInput.WriteLine("go infinite")
        do{
            $s=$p.StandardOutput.ReadLine()
            if($null -eq $s){throw 'Unexpected exit'}
        }while(!$s.StartsWith("info depth 10 "))
        [System.Threading.Thread]::Sleep(3+($i%15))
        $watch.Restart()
        $p.StandardInput.WriteLine("stop")
        do{
            $s=$p.StandardOutput.ReadLine()
            if($null -eq $s){throw 'Unexpected exit'}
        }while(!$s.StartsWith('bestmove '))
        $watch.Stop()
        if($i -ge 4){$times+=$watch.Elapsed.TotalMilliseconds}
    }
    $p.StandardInput.WriteLine('quit')
    if(!$p.WaitForExit(1000)){throw 'Failed quit'}
    $sorted=$times | Sort-Object
    "stop round trip ms with $Iterations samples, median $($sorted[[int]($Iterations*0.5)]) p95 $($sorted[[int]($Iterations*0.95)]) max $($sorted[-1])"
} finally {
    if(!$p.HasExited){$p.Kill()}
    $p.Dispose()
}
