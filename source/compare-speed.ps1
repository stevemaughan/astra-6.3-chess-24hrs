param([string]$A,[string]$B,[int]$Depth=14,[int]$Reps=4)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
Get-Date -Format o
for($i=0;$i -lt $Reps;$i++){
    $order=@($A,$B)
    if($i%2){[array]::Reverse($order)}
    foreach($engine in $order){
        $res=& "$PSScriptRoot/measure.ps1" $engine $Depth
        if($res.Count -ne 12){throw "Only $($res.Count) results"}
        $nodes=0; $ms=0
        foreach($line in $res){
            if($line -match 'nodes (\d+) nps \d+ time (\d+) pv'){
                $nodes+=[long]$Matches[1]; $ms+=[int]$Matches[2]
            }else{throw 'unparsed info'}
        }
        "$engine $nodes nodes $ms ms $([int](1000*$nodes/$ms)) NPS"
    }
}
Get-Date -Format o
