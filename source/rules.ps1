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
function Test-Position([string]$name,[string]$position,[string]$move,[string]$score){
    $p.StandardInput.WriteLine('ucinewgame')
    $p.StandardInput.WriteLine("position fen $position")
    $p.StandardInput.WriteLine('go depth 4')
    $info=''
    do {
        $r=$p.StandardOutput.ReadLineAsync()
        if(!$r.Wait(3000) -or $null -eq $r.Result){throw "Timeout or exit for $name"}
        $s=$r.Result
        if($s.StartsWith('info depth 4 ')){$info=$s}
    }while(!$s.StartsWith('bestmove '))
    if($s -notmatch "^bestmove $move$" -or ($score -and $info -notmatch " score $score nodes ")){throw "Unexpected $name $s $info"}
    "$name $s $info"
}
try{
    [void]$p.Start()
    $p.StandardInput.AutoFlush=$true
    $p.StandardInput.WriteLine('uci')
    $p.StandardInput.WriteLine('setoption name Hash value 256')
    $p.StandardInput.WriteLine('isready')
    Test-Position 'En passant only escape' '8/8/2k5/3pPP2/3PKP2/3PPP2/8/8 w - d6 0 1' 'e5d6' 'cp [0-9]+'
    Test-Position 'No en passant' '8/8/2k5/3pPP2/3PKP2/3PPP2/8/8 w - - 0 1' '0000' ''
    Test-Position 'Rook ending' 'r7/8/8/8/8/2k5/8/K7 w - - 0 1' 'a1b1' '(cp|mate) -[0-9]+'
    Test-Position 'Fifty move draw' 'r7/8/8/8/8/2k5/8/K7 w - - 99 1' 'a1b1' 'cp 0'
    Test-Position 'Third occurrence' 'r7/8/8/8/8/2k5/8/1K6 b - - 0 1 moves a8b8 b1a1 b8a8 a1b1 a8b8 b1a1 b8a8' 'a1b1' 'cp 0'
    Test-Position 'Second occurrence' 'r7/8/8/8/8/2k5/8/1K6 b - - 0 1 moves a8b8 b1a1 b8a8' 'a1b1' '(cp|mate) -[0-9]+'
    Test-Position 'Mate overrides counter' '7k/8/5KQ1/8/8/8/8/8 w - - 99 1' 'g6g7' 'mate 1'
    Test-Position 'Castle mates' '4rkr1/4p1p1/8/8/8/8/8/4K2R w K - 0 1 moves e1g1' '0000' ''
    Test-Position 'Promote to mate' 'k7/2P5/1K6/8/8/8/8/8 w - - 0 1' 'c7c8[qr]' 'mate 1'
    Test-Position 'Underpromotion' 'k7/2P5/1K6/8/8/8/8/8 w - - 0 1 moves c7c8n' 'a8b8' 'cp 0'
    $p.StandardInput.WriteLine('quit')
    if(!$p.WaitForExit(1000)){throw 'Failed quit'}
} finally {
    if(!$p.HasExited){$p.Kill()}
    $p.Dispose()
}
