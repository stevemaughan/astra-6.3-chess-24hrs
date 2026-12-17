param([string]$Test='baseline')
Set-Location (Join-Path $PSScriptRoot '..')
$start=[datetimeoffset]::Parse((Get-Content docs/start_time.txt))
Get-Date -Format o
"Left: $(($start.AddHours(24)-[datetimeoffset]::Now).ToString())"
foreach ($n in ($Test -split ',')){
    $path="source/tests/$n.log"
    if(Test-Path $path){
        "$n completed $((Select-String -Path $path -Pattern '^Finished game').Count)"
        Select-String -Path $path -Pattern '^Games:|^Elo:|forfeit|disconnect|illegal|Timeouts:|Crashed:|^Finished match' | Select-Object -Last 5 | ForEach-Object {$_.Line}
    }
}
Get-Process -Name 'gen*','fit*','fastchess' -ErrorAction SilentlyContinue | Group-Object ProcessName | Select-Object Name,Count
foreach($g in (Get-ChildItem source/build/ -Filter 'self*.bin')){
    "$($g.BaseName) $($g.Length/32)"
}

