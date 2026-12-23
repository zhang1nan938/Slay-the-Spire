[CmdletBinding()]
param(
    [string]$EngineRoot = '',
    [string]$ArchivePath = ''
)

$ErrorActionPreference = 'Stop'

$projectRoot = [System.IO.Path]::GetFullPath(
    (Join-Path $PSScriptRoot '..'))

function Test-CocosEngineRoot {
    param([string]$Root)
    $requiredCMake = Join-Path $Root 'cocos\CMakeLists.txt'
    $requiredJson = Join-Path $Root 'external\json\document.h'
    $versionHeader = Join-Path $Root 'cocos\cocos2d.h'
    if (-not (Test-Path -LiteralPath $requiredCMake -PathType Leaf) -or
        -not (Test-Path -LiteralPath $requiredJson -PathType Leaf) -or
        -not (Test-Path -LiteralPath $versionHeader -PathType Leaf)) {
        return $false
    }
    $versionText = Get-Content -LiteralPath $versionHeader -Raw -Encoding ASCII
    return $versionText -match '#define\s+COCOS2D_VERSION\s+0x00031702'
}

if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    $EngineRoot = Join-Path $projectRoot 'cocos2d'
}
if ([System.IO.Path]::IsPathRooted($EngineRoot)) {
    $enginePath = [System.IO.Path]::GetFullPath($EngineRoot)
}
else {
    $enginePath = [System.IO.Path]::GetFullPath(
        (Join-Path $projectRoot $EngineRoot))
}

if (Test-CocosEngineRoot -Root $enginePath) {
    Write-Host "Cocos2d-x 3.17.2 is already available at $enginePath"
    return
}

if (Test-Path -LiteralPath $enginePath) {
    if (-not (Test-Path -LiteralPath $enginePath -PathType Container)) {
        throw "EngineRoot is a file, not a directory: $enginePath"
    }
    $existingItems = @(Get-ChildItem -LiteralPath $enginePath -Force)
    if ($existingItems.Count -gt 0) {
        throw "EngineRoot already contains files but is not a complete Cocos SDK. Nothing was overwritten: $enginePath"
    }
}

$expectedHash = '621D8C526C3AEF71AF7C024C61CE320040CF0FA0D79C30743B6947B461C2C407'
$downloadUrl = 'https://digitalocean.cocos2d-x.org/Cocos2D-X/cocos2d-x-3.17.2.zip'
$archive = ''
$downloadedArchive = $false
if (-not [string]::IsNullOrWhiteSpace($ArchivePath)) {
    if ([System.IO.Path]::IsPathRooted($ArchivePath)) {
        $archive = [System.IO.Path]::GetFullPath($ArchivePath)
    }
    else {
        $archive = [System.IO.Path]::GetFullPath(
            (Join-Path (Get-Location).Path $ArchivePath))
    }
    if (-not (Test-Path -LiteralPath $archive -PathType Leaf)) {
        throw "The supplied engine archive was not found: $archive"
    }
}
else {
    $downloadDirectory = Join-Path $env:TEMP 'SlayTheSpire-Cocos'
    if (-not (Test-Path -LiteralPath $downloadDirectory -PathType Container)) {
        New-Item -ItemType Directory -Path $downloadDirectory -Force | Out-Null
    }
    $archive = Join-Path $downloadDirectory 'cocos2d-x-3.17.2.zip'
    $curl = Get-Command curl.exe -ErrorAction SilentlyContinue
    if ($null -eq $curl) {
        throw 'curl.exe was not found. Install a recent Windows curl or pass -ArchivePath with a local SDK archive.'
    }

    if (-not (Test-Path -LiteralPath $archive -PathType Leaf)) {
        New-Item -ItemType File -Path $archive | Out-Null
    }
    $downloadedArchive = $true
    $downloadComplete = ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -eq $expectedHash)
    for ($attempt = 1; $attempt -le 5 -and -not $downloadComplete; $attempt++) {
        Write-Host "Downloading Cocos2d-x 3.17.2, attempt $attempt of 5. Partial files are resumed."
        & $curl.Source --fail --location --show-error --connect-timeout 30 --continue-at - --output $archive $downloadUrl
        $curlExitCode = $LASTEXITCODE
        if ($curlExitCode -eq 0) {
            $downloadComplete = $true
            break
        }
        if ($attempt -lt 5) {
            Start-Sleep -Seconds 3
        }
    }
    if (-not $downloadComplete) {
        throw "The Cocos SDK download did not finish. The partial archive is kept for resume: $archive"
    }
}

$actualHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
if ($actualHash -ne $expectedHash) {
    $origin = if ($downloadedArchive) { 'downloaded' } else { 'supplied' }
    throw "The $origin archive SHA-256 does not match the verified Cocos2d-x 3.17.2 archive. Expected $expectedHash but found $actualHash. The archive was left untouched: $archive"
}

$parentPath = Split-Path -Parent $enginePath
if (-not (Test-Path -LiteralPath $parentPath -PathType Container)) {
    New-Item -ItemType Directory -Path $parentPath -Force | Out-Null
}
$stagePath = Join-Path $parentPath (
    '.cocos2d-stage-' + [Guid]::NewGuid().ToString('N'))
$stageFullPath = [System.IO.Path]::GetFullPath($stagePath)
$parentFullPath = [System.IO.Path]::GetFullPath($parentPath).TrimEnd(
    [System.IO.Path]::DirectorySeparatorChar,
    [System.IO.Path]::AltDirectorySeparatorChar)
$stagePrefix = $parentFullPath + [System.IO.Path]::DirectorySeparatorChar
if (-not $stageFullPath.StartsWith(
        $stagePrefix,
        [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "Temporary extraction path is outside the selected SDK parent: $stageFullPath"
}

New-Item -ItemType Directory -Path $stagePath | Out-Null
$stageReady = $false
try {
    Write-Host 'Checking the archive contents before installation.'
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::ExtractToDirectory($archive, $stagePath)
    $sourceEngine = Join-Path $stagePath 'cocos2d-x-3.17.2'
    if (-not (Test-CocosEngineRoot -Root $sourceEngine)) {
        throw 'The verified archive did not contain the expected Cocos2d-x 3.17.2 layout.'
    }

    if (Test-Path -LiteralPath $enginePath -PathType Container) {
        $existingItems = @(Get-ChildItem -LiteralPath $enginePath -Force)
        if ($existingItems.Count -gt 0) {
            throw "EngineRoot became non-empty during setup. Nothing was overwritten: $enginePath"
        }
        foreach ($item in @(Get-ChildItem -LiteralPath $sourceEngine -Force)) {
            Move-Item -LiteralPath $item.FullName -Destination $enginePath
        }
    }
    else {
        Move-Item -LiteralPath $sourceEngine -Destination $enginePath
    }

    if (-not (Test-CocosEngineRoot -Root $enginePath)) {
        throw "The engine files were moved, but the installed SDK failed validation: $enginePath"
    }
    $stageReady = $true
}
finally {
    if ($stageReady -and (Test-Path -LiteralPath $stageFullPath -PathType Container)) {
        Remove-Item -LiteralPath $stageFullPath -Recurse -Force
    }
}

Write-Host "Cocos2d-x 3.17.2 is ready at $enginePath"
