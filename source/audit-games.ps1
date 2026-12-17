param([switch]$IncludeAnchors)
$ErrorActionPreference='Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$files=@('king7ladder','final_stash37','final_koivisto')
if($IncludeAnchors){$files+='anchors'}
foreach($name in $files){
    $pgn=(Resolve-Path "source/tests/$name.pgn").Path
    $focus=if($name -eq 'king7ladder'){'king7'}elseif($name -eq 'anchors'){'koivisto'}else{'final'}
    $w=0; $l=0; $d=0; $asWhite=0; $errors=0
    $games=@{}
    foreach($line in [IO.File]::ReadLines($pgn)){
        if(!$line.StartsWith('[')){continue}
        if($line -match '^\[Round "(\d+)"\]'){$round=[int]$Matches[1]}
        if($line -match '^\[White "([^"]+)"\]'){$white=$Matches[1]}
        if($line -match '^\[Black "([^"]+)"\]'){$black=$Matches[1]}
        if($line -match '^\[Result "([^"]+)"\]'){
            $index=2*$round-[int]($white -eq $focus)
            if($games.ContainsKey($index)){throw "Duplicate color in round $round"}
            if($focus -ne $white -and $focus -ne $black){throw 'Wrong opponent'}
            $games.Add($index,$white)
            if($white -eq $focus){$asWhite++}
            $res=$Matches[1]
            if($res -eq '1/2-1/2'){$d++}
            elseif($res -eq '1-0' -or $res -eq '0-1'){
                if(($res -eq '1-0') -eq ($white -eq $focus)){$w++}else{$l++}
            }else{throw "Result $res"}
        }
        if($line -match '^\[Termination "([^"]+)"\]' -and $Matches[1] -ne 'normal'){$errors++}
        if($line -match '^\[TimeControl "([^"]+)"\]' -and $Matches[1] -ne '10+0.1'){throw 'Unexpected time control'}
    }
    for($i=1;$i -le $games.Count;$i+=2){
        if(!$games.ContainsKey($i) -or !$games.ContainsKey($i+1) -or $games[$i] -eq $games[$i+1]){throw 'Missing pair or colors not swapped'}
    }
    $score=$w+0.5*$d
    $elo=[math]::Round(400*[math]::Log10($score/($games.Count-$score)),2)
    "$name | $focus | $($games.Count) games | $asWhite white | $w W, $l L, $d D | $score points | $elo Elo | $errors abnormal terminations"
}
