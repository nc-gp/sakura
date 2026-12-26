param(
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $PSScriptRoot "offset_tests.vcxproj"
$msbuild = Join-Path $env:ProgramFiles "Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"

if (-not (Test-Path $msbuild)) {
    $command = Get-Command MSBuild.exe -ErrorAction SilentlyContinue
    if (-not $command) {
        Write-Error "MSBuild.exe not found. Run this from a Visual Studio Developer PowerShell or install Visual Studio 2022 Build Tools."
        exit 1
    }
    $msbuild = $command.Source
}

& $msbuild $project /p:Configuration=$Configuration /p:Platform=Win32 /m /v:m /nologo
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$exe = Join-Path $PSScriptRoot "bin\$Configuration\offset_tests.exe"
$source = Join-Path $root "sakura\source\offsets\offset.cpp"
& $exe $source
exit $LASTEXITCODE
