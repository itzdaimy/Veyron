[CmdletBinding()]
param(
    [string]$BuildDir = 'build',
    [string]$Configuration = 'Release',
    [string]$OutputDir = 'bin/dist'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

function Resolve-ProjectPath([string]$path) {
    [System.IO.Path]::GetFullPath([System.IO.Path]::Combine($root, $path))
}

$version = & (Join-Path $PSScriptRoot 'version.ps1')
$plugin = Join-Path (Resolve-ProjectPath $BuildDir) "$Configuration\Veyron.asi"
if (-not (Test-Path -LiteralPath $plugin)) {
    throw "No build found at $plugin. Build the $Configuration configuration first."
}

$output = Resolve-ProjectPath $OutputDir
$name = "Veyron-$version-windows-x64"
$staging = Join-Path $output $name
$archive = Join-Path $output "$name.zip"
$loosePlugin = Join-Path $output 'Veyron.asi'
$checksums = Join-Path $output 'SHA256SUMS.txt'

foreach ($path in @($staging, $archive, $loosePlugin, $checksums)) {
    if (Test-Path -LiteralPath $path) {
        Remove-Item -LiteralPath $path -Recurse -Force
    }
}
New-Item -ItemType Directory -Path $staging -Force | Out-Null

$bundle = [ordered]@{
    'documentation\installation.md' = 'INSTALL.md'
    'CHANGELOG.md'                  = 'CHANGELOG.md'
    'LICENSE'                       = 'LICENSE.txt'
    'THIRD_PARTY_NOTICES.md'        = 'THIRD_PARTY_NOTICES.md'
}
Copy-Item -LiteralPath $plugin -Destination $staging
foreach ($file in $bundle.GetEnumerator()) {
    Copy-Item -LiteralPath (Join-Path $root $file.Key) -Destination (Join-Path $staging $file.Value)
}

Compress-Archive -Path (Join-Path $staging '*') -DestinationPath $archive
Copy-Item -LiteralPath $plugin -Destination $loosePlugin
Remove-Item -LiteralPath $staging -Recurse -Force

$sums = foreach ($file in @($archive, $loosePlugin)) {
    $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $(Split-Path -Leaf $file)"
}
[System.IO.File]::WriteAllText($checksums, (($sums -join "`n") + "`n"))

Write-Host "Packaged Veyron $version"
Get-ChildItem -LiteralPath $output -File | ForEach-Object { Write-Host "  $($_.FullName)" }
