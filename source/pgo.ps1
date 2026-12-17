param([Parameter(Mandatory)][string]$Name,[int]$Width=256,[int]$Depth=12)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Get-Date -Format o
if(Test-Path "source/build/$Name.exe"){throw 'Build name in use'}
$flags=@('-DNEURAL',"-DWIDTH=$Width",'-fno-trapping-math')
& "$PSScriptRoot/build.ps1" -Name $Name -Flags ($flags+@('-fprofile-generate'))
$positions=Get-Content source/bench.cpp | Where-Object {$_.Trim() -match '^"[rnbqkpRNBQKP1-8].* [wb] '} | ForEach-Object { $_.Trim().Trim('"',',') }
if($positions.Count -ne 12){throw 'Missing positions'}
$p=New-Object System.Diagnostics.Process
$p.StartInfo.FileName=(Resolve-Path "source/build/$Name.exe").Path
$p.StartInfo.UseShellExecute=$false
$p.StartInfo.CreateNoWindow=$true
$p.StartInfo.RedirectStandardInput=$true
$p.StartInfo.RedirectStandardOutput=$true
try{
    [void]$p.Start()
    $p.StandardInput.WriteLine('uci')
    $p.StandardInput.WriteLine('setoption name Hash value 64')
    $p.StandardInput.WriteLine('isready')
    foreach ($fen in $positions){
        $p.StandardInput.WriteLine('ucinewgame')
        $p.StandardInput.WriteLine("position fen $fen")
        $p.StandardInput.WriteLine("go depth $Depth")
        $p.StandardInput.Flush()
        do{
            $read=$p.StandardOutput.ReadLineAsync()
            if(!$read.Wait(30000) -or $null -eq $read.Result){throw 'PGO training failed'}
            $line=$read.Result
            if($line -match "^info depth $Depth "){Write-Output $line}
        }while($line -notmatch '^bestmove ')
    }
    $p.StandardInput.WriteLine('quit')
    $p.StandardInput.Flush()
    if(!$p.WaitForExit(10000) -or $p.ExitCode -ne 0){throw 'Failed to finish profiling'}
} finally {
    if(!$p.HasExited){$p.Kill()}
    $p.Dispose()
}
Get-Date -Format o
& "$PSScriptRoot/build.ps1" -Name $Name -Flags ($flags+@('-fprofile-use','-fprofile-correction','-Werror=missing-profile'))
& "$PSScriptRoot/check.ps1" -Exe "source/build/$Name.exe"
$out=resources/fastchess/fastchess.exe --compliance "source/build/$Name.exe"
if(!($out -match 'Engine passed all compliance checks')){throw 'Compliance failure'}
$out | Select-Object -Last 1
Get-Date -Format o
