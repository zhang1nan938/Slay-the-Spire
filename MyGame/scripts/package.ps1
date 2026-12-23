[CmdletBinding()]
param(
    [string]$BuildDir = '',
    [string]$EngineRoot = '',
    [string]$OutFile = '',
    [string]$CrtDir = ''
)
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (!$BuildDir) { $BuildDir = Join-Path $project 'build-local' }
if (!$EngineRoot) { $EngineRoot = Join-Path $project 'cocos2d' }
if (!$OutFile) { $OutFile = Join-Path $BuildDir 'MyGame-Win32.zip' }
if (Test-Path -LiteralPath $OutFile) { throw "Output already exists: $OutFile" }
if (!$CrtDir) {
    $vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
    $install = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $CrtDir = Get-ChildItem -Directory -Path "$install\VC\Redist\MSVC\*\x86\Microsoft.VC*.CRT" |
        Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (!$CrtDir) { throw 'Pass -CrtDir pointing to the VS x86 CRT redist folder.' }
$bin = Join-Path $BuildDir 'bin\MyGame\Release'
$stage = Join-Path $BuildDir ('package-' + [Guid]::NewGuid().ToString('N'))
$game = Join-Path $stage 'MyGame'
New-Item -ItemType Directory -Path "$game\Resources\fonts","$game\Docs" -Force | Out-Null
# Include only the DLLs imported by this build and their app-local dependencies.
foreach ($file in @('MyGame.exe','glew32.dll','libmpg123.dll','libogg.dll','libvorbis.dll','libvorbisfile.dll','OpenAL32.dll','zlib1.dll','msvcr110.dll')) {
    Copy-Item -LiteralPath (Join-Path $bin $file) -Destination $game
}
foreach ($file in @('msvcp140.dll','vcruntime140.dll','msvcp140_1.dll','msvcp140_2.dll','msvcp140_atomic_wait.dll')) {
    Copy-Item -LiteralPath (Join-Path $CrtDir $file) -Destination $game
}
foreach ($folder in @('art','audio')) {
    Copy-Item -Recurse -LiteralPath "$project\Resources\$folder" -Destination "$game\Resources"
}
Copy-Item -LiteralPath "$project\Resources\fonts\NotoSansSC-Regular.otf" -Destination "$game\Resources\fonts"
Copy-Item -Recurse -LiteralPath "$project\Docs\Licenses" -Destination "$game\Docs"
Copy-Item -Recurse -LiteralPath "$EngineRoot\licenses" -Destination "$game\Docs\CocosLicenses"
Copy-Item -LiteralPath "$project\Docs\第三方与素材.md","$project\Docs\Content.md","$project\Docs\AI使用说明.md" -Destination "$game\Docs"
$guide = Get-Content -LiteralPath "$project\Docs\双机联调.txt" -Raw -Encoding UTF8
[IO.File]::WriteAllText("$game\先读我-双机联调.txt", $guide, [Text.UTF8Encoding]::new($true))
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($stage, [IO.Path]::GetFullPath($OutFile), [IO.Compression.CompressionLevel]::Optimal, $false, [Text.Encoding]::UTF8)
Write-Host "Archive: $OutFile"
Write-Host "Unpacked copy: $game"
