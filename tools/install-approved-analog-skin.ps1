[CmdletBinding()]
param([string]$BuildDir = 'build/win-x64')

# Update existing local A01-A10 installations from the tested build.
# Every overwritten file is backed up and hash-verified before any replacement.
# This does not package a customer release or change build/licensing settings.
$ErrorActionPreference = 'Stop'
$repoRoot = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$artifactRoot = [IO.Path]::GetFullPath((Join-Path $repoRoot $BuildDir))
$vstRoots = @(
    [IO.Path]::GetFullPath((Join-Path $env:ProgramFiles 'Common Files/VST3')),
    [IO.Path]::GetFullPath((Join-Path $env:ProgramFiles 'Common Files/VST3/Amanorsac Studio')),
    [IO.Path]::GetFullPath((Join-Path $env:LOCALAPPDATA 'Programs/Common/VST3/Amanorsac Studio'))
)
$appRoot = [IO.Path]::GetFullPath((Join-Path $env:LOCALAPPDATA 'Programs/Amanorsac Analog Bundle/Standalone'))
$allowedRoots = @($vstRoots) + @($appRoot)
$operations = [Collections.Generic.List[object]]::new()
$bundleCount = 0
$appCount = 0

function Assert-InstallPath([string]$Path) {
    $absolute = [IO.Path]::GetFullPath($Path)
    foreach ($allowed in $allowedRoots) {
        if ($absolute.StartsWith($allowed.TrimEnd('\', '/') + [IO.Path]::DirectorySeparatorChar,
                                  [StringComparison]::OrdinalIgnoreCase)) { return }
    }
    throw "Destination is outside the verified installation roots: $absolute"
}

function Add-FileUpdate([string]$Source, [string]$Destination, [string]$Product) {
    Assert-InstallPath $Destination
    $operations.Add([pscustomobject]@{
        Product = $Product; Source = $Source; Destination = $Destination
        SourceHash = (Get-FileHash -LiteralPath $Source -Algorithm SHA256).Hash
        PreviousHash = $null; Backup = $null; Status = 'planned'
    })
}

foreach ($number in 1..10) {
    $id = 'A{0:D2}' -f $number
    $release = Join-Path $artifactRoot ('Amanorsac' + $id + '_artefacts/Release')
    $bundles = @(Get-ChildItem -LiteralPath (Join-Path $release 'VST3') -Directory -Filter '*.vst3')
    if ($bundles.Count -ne 1) { throw "Expected one built VST3 bundle for $id" }
    $sourceBundle = $bundles[0]
    $sourceFiles = @(Get-ChildItem -LiteralPath $sourceBundle.FullName -Recurse -File)
    if ($sourceFiles.Count -lt 2) { throw "Incomplete built VST3 bundle for $id" }
    foreach ($vstRoot in $vstRoots) {
        $destinationBundle = Join-Path $vstRoot $sourceBundle.Name
        if (-not (Test-Path -LiteralPath $destinationBundle -PathType Container)) { continue }
        foreach ($file in $sourceFiles) {
            $relative = $file.FullName.Substring($sourceBundle.FullName.Length + 1)
            Add-FileUpdate $file.FullName (Join-Path $destinationBundle $relative) $id
        }
        $bundleCount++
    }
    $appName = [IO.Path]::GetFileNameWithoutExtension($sourceBundle.Name) + '.exe'
    $sourceApp = Join-Path $release ('Standalone/' + $appName)
    if (-not (Test-Path -LiteralPath $sourceApp -PathType Leaf)) { throw "Missing standalone build for $id" }
    $destinationApp = Join-Path $appRoot $appName
    if (Test-Path -LiteralPath $destinationApp -PathType Leaf) {
        Add-FileUpdate $sourceApp $destinationApp $id
        $appCount++
    }
}
if ($operations.Count -eq 0) { throw 'No existing analog installations found in the known locations.' }

$backupRoot = Join-Path $artifactRoot ('local-install-backups/kente-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0, 8))
if (-not ([IO.Path]::GetFullPath($backupRoot)).StartsWith($artifactRoot + [IO.Path]::DirectorySeparatorChar,
                                                        [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Backup path must stay inside the selected build directory.'
}
New-Item -ItemType Directory -Path $backupRoot | Out-Null
$manifestPath = Join-Path $backupRoot 'manifest.json'
function Save-Manifest {
    [pscustomobject]@{ Bundles = $bundleCount; Standalones = $appCount; Files = @($operations.ToArray()) } |
        ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $manifestPath -Encoding utf8
}

# Complete all backups before touching any installed file.
$index = 0
foreach ($operation in $operations) {
    if (Test-Path -LiteralPath $operation.Destination -PathType Leaf) {
        $operation.PreviousHash = (Get-FileHash -LiteralPath $operation.Destination -Algorithm SHA256).Hash
        $operation.Backup = Join-Path $backupRoot ('{0:D3}-{1}' -f $index, [IO.Path]::GetFileName($operation.Destination))
        Copy-Item -LiteralPath $operation.Destination -Destination $operation.Backup
        if ((Get-FileHash -LiteralPath $operation.Backup -Algorithm SHA256).Hash -ne $operation.PreviousHash) {
            throw "Backup verification failed: $($operation.Destination)"
        }
    }
    $operation.Status = 'backed-up'
    $index++
}
Save-Manifest

try {
    foreach ($operation in $operations) {
        Assert-InstallPath $operation.Destination
        New-Item -ItemType Directory -Force -Path ([IO.Path]::GetDirectoryName($operation.Destination)) | Out-Null
        $staged = $operation.Destination + '.kente-' + [guid]::NewGuid().ToString('N') + '.tmp'
        Assert-InstallPath $staged
        Copy-Item -LiteralPath $operation.Source -Destination $staged
        Move-Item -LiteralPath $staged -Destination $operation.Destination -Force
        $operation.Status = 'replaced'
        if ((Get-FileHash -LiteralPath $operation.Destination -Algorithm SHA256).Hash -ne $operation.SourceHash) {
            throw "Installed file verification failed: $($operation.Destination)"
        }
        $operation.Status = 'verified'
    }
    Save-Manifest
}
catch {
    foreach ($operation in $operations | Where-Object { $_.Status -in @('replaced', 'verified') }) {
        Assert-InstallPath $operation.Destination
        if ($operation.Backup) {
            Copy-Item -LiteralPath $operation.Backup -Destination $operation.Destination -Force
            $operation.Status = 'rolled-back'
        }
    }
    Save-Manifest
    throw
}
Write-Output "Updated $bundleCount existing VST3 bundles and $appCount per-user Standalone apps."
Write-Output "Verified $($operations.Count) installed files against build SHA-256 hashes."
Write-Output "Backup manifest: $manifestPath"
