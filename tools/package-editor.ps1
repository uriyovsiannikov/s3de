$ErrorActionPreference = 'Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
& .\build.bat editor
if ($LASTEXITCODE) { throw 'Editor build failed' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$base = Join-Path $PWD "out\S3DE-Editor-$stamp"
$check = "$base-check"
New-Item -ItemType Directory -Path "$base\Workspace" | Out-Null
Copy-Item -Path 'out\S3DE Editor.exe','out\Player.exe','out\*.hlsl*','out\*.s3c','out\*.fx','docs\editor.md' -Destination $base
foreach ($file in 'lantern.obj','moth.gltf','paving.bmp','beacon.s3s') {
    Copy-Item -LiteralPath "assets\$file" -Destination "$base\Workspace"
}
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
Get-Item "$base.zip" | Format-List FullName,Length
