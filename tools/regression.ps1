param([string]$Device='warp',[double]$Tolerance=0.25,[string]$Candidate)
$ErrorActionPreference='Stop'
$stem=if($Device -eq 'gpu'){'hardware'}else{'benchmark'}
$reference="out/ref-$stem.csv"
if(!$Candidate){$Candidate="out/$stem.csv"}
function Get-FrameMedians([string]$File) {
    $rows=Import-Csv -LiteralPath $File
    $result=@{}
    foreach($mode in 'direct','indirect'){
        $samples=@($rows | Where-Object mode -eq $mode)
        if($samples.Count -lt 20){throw "Insufficient $mode samples in $File"}
        foreach($group in 'CPU','GPU'){
            $times=foreach($s in $samples){
                if($s.submitted -ne '32768' -or [int]$s.frustum -le 0){throw 'Different workload'}
                if($group -eq 'CPU'){[double]$s.gather+[double]$s.submit}
                else{[double]$s.shadowGPU+[double]$s.depthGPU+[double]$s.lightsGPU+[double]$s.colorGPU+[double]$s.postGPU}
            }
            $sorted=@($times | Sort-Object)
            $idx=[int][Math]::Floor($sorted.Count/2)
            $median=($sorted[$idx]+$sorted[$sorted.Count-1-$idx])/2
            if(!($median -gt 0) -or [double]::IsInfinity($median)){throw "Invalid $group time"}
            $result["$mode $group"]=$median
        }
    }
    return $result
}
$actual=Get-FrameMedians $Candidate
if(!(Test-Path -LiteralPath $reference)){
    Copy-Item -LiteralPath $Candidate -Destination $reference -ErrorAction Stop
    Write-Output "Established local baseline in $reference"
    exit 0
}
$base=Get-FrameMedians $reference
$failed=$false
foreach($name in ($actual.Keys | Sort-Object)){
    $ratio=$actual[$name]/$base[$name]
    Write-Output ('{0}   {1:F3} -> {2:F3} ms   {3:P1}' -f $name,$base[$name],$actual[$name],($ratio-1))
    if($ratio -gt 1+$Tolerance){$failed=$true}
}
if($failed){throw "Performance regression exceeds $Tolerance"}
