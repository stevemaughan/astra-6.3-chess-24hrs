param([int]$First,[int]$Count,[int]$Nodes,[int]$Samples,[string]$Generator='gen1')
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Get-Date -Format o
for ($i=$First; $i -lt ($First+$Count); $i++) {
    $out="source/build/self$i"
    if(Test-Path "$out.bin"){throw "Already present: $out"}
    $p=Start-Process -FilePath "source/build/$Generator.exe" -WindowStyle Hidden -ArgumentList "$i $Nodes $Samples $out.bin" -RedirectStandardOutput "$out.log" -RedirectStandardError "$out.err" -PassThru
    Write-Output "seed $i PID $($p.Id)"
}
