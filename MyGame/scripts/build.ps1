[CmdletBinding()]
param(
    [string]$EngineRoot = '',
    [string]$BuildDir = '',
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [switch]$TestsOnly,
    [switch]$SetupEngine,
    [switch]$Run
)

$ErrorActionPreference = 'Stop'
$projectRoot = [System.IO.Path]::GetFullPath(
    (Join-Path $PSScriptRoot '..'))

function Resolve-ProjectPath {
    param(
        [string]$Path,
        [string]$BasePath
    )
    if ([System.IO.Path]::IsPathRooted($Path)) {
        return [System.IO.Path]::GetFullPath($Path)
    }
    return [System.IO.Path]::GetFullPath((Join-Path $BasePath $Path))
}

function Get-VisualStudioInstallations {
    $installerRoot = ${env:ProgramFiles(x86)}
    if ([string]::IsNullOrWhiteSpace($installerRoot)) {
        $installerRoot = $env:ProgramFiles
    }
    if ([string]::IsNullOrWhiteSpace($installerRoot)) {
        return @()
    }
    $vswhere = Join-Path $installerRoot 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) {
        return @()
    }

    $installations = @()
    foreach ($major in @(18, 17)) {
        $versionRange = "[$major.0,$($major + 1).0)"
        $paths = @(& $vswhere -all -products '*' -version $versionRange -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath)
        if ($LASTEXITCODE -ne 0) { continue }
        foreach ($path in $paths) {
            if ([string]::IsNullOrWhiteSpace([string]$path)) { continue }
            $installations += [pscustomobject]@{
                Root = [System.IO.Path]::GetFullPath([string]$path)
                Year = if ($major -eq 18) { 2026 } else { 2022 }
            }
        }
    }
    return @($installations | Sort-Object Year -Descending)
}

function Find-CMakeTools {
    $pathCMakeCommand = Get-Command cmake.exe -ErrorAction SilentlyContinue
    $pathCTestCommand = Get-Command ctest.exe -ErrorAction SilentlyContinue
    $pathCMake = ''
    $pathCTest = ''
    if ($null -ne $pathCMakeCommand) {
        $pathCMake = $pathCMakeCommand.Source
    }
    if ($null -ne $pathCTestCommand) {
        $pathCTest = $pathCTestCommand.Source
    }

    $installations = @(Get-VisualStudioInstallations)
    foreach ($installation in $installations) {
        $cmakeBin = Join-Path $installation.Root 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
        $vsCMake = Join-Path $cmakeBin 'cmake.exe'
        $vsCTest = Join-Path $cmakeBin 'ctest.exe'
        if ((Test-Path -LiteralPath $vsCMake -PathType Leaf) -and
            (Test-Path -LiteralPath $vsCTest -PathType Leaf)) {
            $candidateCMake = $vsCMake
            $candidateCTest = $vsCTest
        }
        elseif (-not [string]::IsNullOrWhiteSpace($pathCMake) -and
                -not [string]::IsNullOrWhiteSpace($pathCTest)) {
            $candidateCMake = $pathCMake
            $candidateCTest = $pathCTest
        }
        else {
            continue
        }

        $generator = if ($installation.Year -eq 2026) {
            'Visual Studio 18 2026'
        }
        else {
            'Visual Studio 17 2022'
        }
        $helpText = (& $candidateCMake --help 2>&1 | Out-String)
        $helpExitCode = $LASTEXITCODE
        if ($helpExitCode -ne 0 -or
            $helpText.IndexOf(
                $generator,
                [System.StringComparison]::OrdinalIgnoreCase) -lt 0) {
            continue
        }

        return [pscustomobject]@{
            CMake = $candidateCMake
            CTest = $candidateCTest
            Generator = $generator
            VisualStudioYear = $installation.Year
        }
    }

    throw 'CMake and CTest for Visual Studio 2022 or 2026 were not found. Add both tools to PATH or install the Visual C++ CMake tools, then run this script from PowerShell 5.1.'
}

if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    $EngineRoot = Join-Path $projectRoot 'cocos2d'
}
if ([string]::IsNullOrWhiteSpace($BuildDir)) {
    $BuildDir = Join-Path $projectRoot 'build-local'
}
$enginePath = Resolve-ProjectPath -Path $EngineRoot -BasePath $projectRoot
$buildPath = Resolve-ProjectPath -Path $BuildDir -BasePath $projectRoot

if ($TestsOnly -and $Run) {
    throw '-Run is not available with -TestsOnly because that build does not create the game executable.'
}

if ($SetupEngine) {
    $setupScript = Join-Path $PSScriptRoot 'setup-engine.ps1'
    if (-not (Test-Path -LiteralPath $setupScript -PathType Leaf)) {
        throw "Engine setup script not found: $setupScript"
    }
    & $setupScript -EngineRoot $enginePath
}

$engineCMake = Join-Path $enginePath 'cocos\CMakeLists.txt'
$rapidJsonHeader = Join-Path $enginePath 'external\json\document.h'
$versionHeader = Join-Path $enginePath 'cocos\cocos2d.h'
if (-not (Test-Path -LiteralPath $engineCMake -PathType Leaf)) {
    throw "Cocos2d-x was not found at $enginePath. Run scripts/setup-engine.ps1, or pass -SetupEngine to build.ps1."
}
if (-not (Test-Path -LiteralPath $rapidJsonHeader -PathType Leaf)) {
    throw "RapidJSON was not found at $rapidJsonHeader. Use the complete Cocos2d-x 3.17.2 SDK."
}
if (-not (Test-Path -LiteralPath $versionHeader -PathType Leaf) -or
    (Get-Content -LiteralPath $versionHeader -Raw -Encoding ASCII) -notmatch '#define\s+COCOS2D_VERSION\s+0x00031702') {
    throw "The engine at $enginePath is not Cocos2d-x 3.17.2."
}

$tools = Find-CMakeTools
Write-Host "Using $($tools.Generator) with $($tools.CMake)"
Write-Host "Engine root: $enginePath"
Write-Host "Build directory: $buildPath"

$configureArgs = @(
    '-S', $projectRoot,
    '-B', $buildPath,
    '-G', $tools.Generator,
    '-A', 'Win32',
    "-DCOCOS2DX_ROOT_PATH:PATH=$enginePath",
    "-DRAPIDJSON_DIR:PATH=$(Join-Path $enginePath 'external\json')",
    '-DBUILD_TESTING:BOOL=ON'
)
$cmakeVersionText = (& $tools.CMake --version 2>&1 | Out-String)
if ($cmakeVersionText -match 'cmake version ([0-9]+)\.') {
    if ([int]$Matches[1] -ge 4) {
        $configureArgs += '-DCMAKE_POLICY_VERSION_MINIMUM:STRING=3.5'
    }
}
if ($TestsOnly) {
    $configureArgs += '-DD_TESTS_ONLY:BOOL=ON'
}
else {
    $configureArgs += '-DD_TESTS_ONLY:BOOL=OFF'
}

& $tools.CMake @configureArgs
$configureExitCode = $LASTEXITCODE
if ($configureExitCode -ne 0) {
    throw "CMake configuration failed with exit code $configureExitCode."
}

$jobCount = 2
Write-Host "Building $Configuration with $jobCount parallel jobs."
& $tools.CMake --build $buildPath --config $Configuration --parallel $jobCount
$buildExitCode = $LASTEXITCODE
if ($buildExitCode -ne 0) {
    throw "CMake build failed with exit code $buildExitCode."
}

Write-Host 'Running CTest.'
$testExitCode = 0
Push-Location -LiteralPath $buildPath
try {
    & $tools.CTest -C $Configuration --output-on-failure
    $testExitCode = $LASTEXITCODE
}
finally {
    Pop-Location
}
if ($testExitCode -ne 0) {
    throw "CTest failed with exit code $testExitCode."
}

if ($Run) {
    $executable = Join-Path $buildPath (
        'bin\MyGame\' + $Configuration + '\MyGame.exe')
    if (-not (Test-Path -LiteralPath $executable -PathType Leaf)) {
        throw "The game executable was not found after building: $executable"
    }
    Write-Host "Starting $executable"
    $gameProcess = Start-Process -FilePath $executable -WorkingDirectory (Split-Path -Parent $executable) -Wait -PassThru
    if ($gameProcess.ExitCode -ne 0) {
        throw "The game exited with code $($gameProcess.ExitCode)."
    }
}

Write-Host 'Build and tests completed successfully.'
