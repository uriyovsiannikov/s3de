$ErrorActionPreference = 'Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
& .\build.bat editor
if ($LASTEXITCODE) { throw 'Editor build failed' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$base = Join-Path $PWD "out\S3DE-Editor-$stamp"
$check = "$base-check"
New-Item -ItemType Directory -Path "$base\Workspace" | Out-Null
Copy-Item -Path 'out\S3DE Editor.exe','out\Player.exe','out\SamplePlayer.exe','out\*.hlsl*','out\*.s3c','out\*.fx','docs\editor.md','docs\game-runtime.md' -Destination $base
foreach ($file in 'lantern.obj','moth.gltf','paving.bmp','beacon.s3s') {
    Copy-Item -LiteralPath "assets\$file" -Destination "$base\Workspace"
}
New-Item -ItemType Directory -Path "$base\assets" | Out-Null
foreach ($file in 'demo.s3pak','pine.s3geo','beacon.s3s') {
    Copy-Item -LiteralPath "out\assets\$file" -Destination "$base\assets"
}
$sample = Start-Process -FilePath "$base\S3DE Editor.exe" -ArgumentList '--samples' -WindowStyle Hidden -Wait -PassThru
if ($sample.ExitCode -ne 0) { throw 'Failed to generate example maps' }
if ((Get-Item "$base\S3DE Editor.exe").Length -gt 5MB) { throw 'Editor exceeds 5 MiB' }
[IO.Compression.ZipFile]::CreateFromDirectory($base,"$base.zip")
[IO.Compression.ZipFile]::ExtractToDirectory("$base.zip",$check)
function Invoke-EditorCheck($exe,$flag) {
    $result = Start-Process -FilePath $exe -ArgumentList $flag -WindowStyle Hidden -WorkingDirectory $env:TEMP -PassThru -Wait
    if ($result.ExitCode -ne 0) { throw "Failed $exe $flag" }
    Write-Output "Passed $exe $flag"
}
Invoke-EditorCheck "$check\S3DE Editor.exe" '--smoke'
Invoke-EditorCheck "$check\S3DE Editor.exe" '--window-test'
$game = Get-ChildItem -Path "$check\EditorTest-*\Builds\Game-*\Game.exe" -File
if (@($game).Count -ne 1) { throw 'Expected one exported game' }
Invoke-EditorCheck $game.FullName '--smoke'
Invoke-EditorCheck "$check\S3DE Editor.exe" '--maps-test'
$levels = Get-ChildItem -Path "$check\MapTest-*\Builds\Game-*\Game.exe" -File
if (@($levels).Count -ne 1) { throw 'Expected a single six-scene build' }
Invoke-EditorCheck $levels.FullName '--smoke'
foreach ($i in 1..6) {
    Invoke-EditorCheck $levels.FullName "--smoke --scene=$i"
}
foreach ($build in @($game,$levels)) {
    if (@(Get-ChildItem -LiteralPath $build.DirectoryName).Count -ne 2) { throw 'Expected EXE and S3PAK only' }
    if (!(Test-Path -LiteralPath "$($build.DirectoryName)\Game.s3pak")) { throw 'Missing release archive' }
}
$profiles = Get-ChildItem -Path "$check\MapTest-*\Builds\Travel-*\Travel.exe" -File
if (@($profiles).Count -ne 2) { throw 'Expected Release and Debug profiles' }
foreach ($profile in $profiles) {
    if ($profile.VersionInfo.ProductName -ne 'Travel' -or $profile.VersionInfo.FileVersion -ne '2.4.7' -or $profile.VersionInfo.CompanyName -ne 'S3DE Tests') { throw 'Missing game metadata' }
    if ($profile.VersionInfo.IsDebug) {
        foreach ($asset in 'Assets\Audio\travel.wav','Scripts\travel.s3s','Settings\Scripts.tsv','forward.hlsl') {
            if (!(Test-Path -LiteralPath (Join-Path $profile.DirectoryName $asset))) { throw "Missing $asset" }
        }
    }
    Invoke-EditorCheck $profile.FullName '--smoke --expect-scene=2'
    Invoke-EditorCheck $profile.FullName '--smoke --scene=5 --expect-scene=2'
}
Get-Item "$base.zip" | Format-List FullName,Length
