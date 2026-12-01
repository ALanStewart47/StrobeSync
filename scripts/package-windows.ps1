#Requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$QtRoot,
    [Parameter(Mandatory)][string]$MingwRoot,
    [string]$Ninja = 'ninja'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$qt = (Resolve-Path -LiteralPath $QtRoot).Path
$mingw = (Resolve-Path -LiteralPath $MingwRoot).Path
$build = Join-Path $root 'build\windows-release'
$dist = Join-Path $root 'dist'
$stage = Join-Path $build ('stage-' + [guid]::NewGuid().ToString('N'))
$previousPath = $env:PATH

function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}

try {
    $env:PATH = "$qt\bin;$mingw\bin;$previousPath"
    $ninjaExe = (Get-Command $Ninja -CommandType Application -ErrorAction Stop).Source
    Invoke-Checked cmake @('-S', $root, '-B', $build, '-G', 'Ninja',
        '-DCMAKE_BUILD_TYPE=Release', '-DBUILD_TESTING=ON', "-DCMAKE_PREFIX_PATH=$qt",
        "-DCMAKE_CXX_COMPILER=$mingw/bin/g++.exe", "-DCMAKE_MAKE_PROGRAM=$ninjaExe")
    Invoke-Checked cmake @('--build', $build, '--config', 'Release', '--parallel')
    Invoke-Checked ctest @('--test-dir', $build, '-C', 'Release', '--output-on-failure')

    New-Item -ItemType Directory -Force -Path $stage, $dist | Out-Null
    Invoke-Checked cmake @('--install', $build, '--config', 'Release', '--prefix', $stage)
    $exe = Join-Path $stage 'StrobeSync.exe'
    # The GUI uses Fusion, the built-in PNG reader and the Windows raster paint engine.
    Invoke-Checked "$qt\bin\windeployqt.exe" @('--release', '--compiler-runtime',
        '--no-translations', '--no-opengl-sw', '--no-system-d3d-compiler', '--no-system-dxc-compiler',
        '--skip-plugin-types', 'generic,iconengines,imageformats,styles,networkinformation,tls',
        '--exclude-plugins', 'qdirect2d', '--dir', $stage, $exe)
    Set-Content -LiteralPath (Join-Path $stage 'qt.conf') -Encoding Ascii -Value '[Paths]', 'Prefix=.', 'Plugins=.'
    foreach ($file in 'README.md', 'CONTRIBUTING.md', 'THIRD_PARTY.md', 'LICENSE') {
        Copy-Item -LiteralPath (Join-Path $root $file) -Destination $stage
    }
    foreach ($dir in 'docs', 'licenses') {
        Copy-Item -LiteralPath (Join-Path $root $dir) -Destination $stage -Recurse
    }
    $notices = Join-Path $stage 'licenses'
    foreach ($component in 'gcc', 'winpthreads', 'mingw-w64') {
        Copy-Item -LiteralPath "$mingw\licenses\$component" -Destination $notices -Recurse
    }
    $sbom = Get-ChildItem -Path "$qt\sbom\qtbase-*.spdx" -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -notlike '*.source.spdx' }
    foreach ($file in $sbom) { Copy-Item -LiteralPath $file.FullName -Destination $notices }

    $version = (Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
    $zip = Join-Path $dist "StrobeSync-$version-windows-x64.zip"
    $tempZip = "$stage.zip"
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($stage, $tempZip)
    & (Join-Path $PSScriptRoot 'test-portable.ps1') -Archive $tempZip
    if ([IO.File]::Exists($zip)) {
        [IO.File]::Replace($tempZip, $zip, [NullString]::Value)
    } else {
        [IO.File]::Move($tempZip, $zip)
    }
    Write-Output $zip
} finally {
    $env:PATH = $previousPath
    $fullStage = [IO.Path]::GetFullPath($stage)
    if ([IO.Path]::GetDirectoryName($fullStage) -eq [IO.Path]::GetFullPath($build) -and
        [IO.Path]::GetFileName($fullStage) -match '^stage-[0-9a-f]{32}$') {
        if (Test-Path -LiteralPath $fullStage) { Remove-Item -LiteralPath $fullStage -Recurse -Force }
        if (Test-Path -LiteralPath "$fullStage.zip") { Remove-Item -LiteralPath "$fullStage.zip" -Force }
    }
}
