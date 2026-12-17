param([string]$Base,[string]$Test,[int]$Depth=14,[int]$Repeat=4,[int]$WaitFor=0,[int]$Width=256)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Get-Date -Format o
& "$PSScriptRoot/bench-build.ps1" $Test $Width
if($WaitFor){
    while(Get-Process -Id $WaitFor -ErrorAction SilentlyContinue){Start-Sleep -Seconds 2}
}
Get-Date -Format o
for($i=1;$i -le $Repeat;$i++){
    $a=@($Base,$Test)
    if($i%2 -eq 0){[Array]::Reverse($a)}
    foreach($engine in $a){
        $res=& "source/build/$engine.exe" $Depth
        if($LASTEXITCODE -ne 0){throw "Benchmark failed $engine"}
        $res | Set-Content "source/build/$engine.bench" -Encoding ascii
        "$engine $($res[-1])"
    }
    $diff=Compare-Object (Get-Content "source/build/$Base.bench" | Select-Object -SkipLast 1) (Get-Content "source/build/$Test.bench" | Select-Object -SkipLast 1)
    if($diff){$diff;throw 'Search output changed'}
}
Get-Date -Format o
