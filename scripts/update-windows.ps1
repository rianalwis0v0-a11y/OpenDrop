[CmdletBinding()]
param(
    [string]$InstallDir = (Join-Path $env:LOCALAPPDATA "OpenDrop\bin"),
    [string]$VersionFile = (Join-Path $env:LOCALAPPDATA "OpenDrop\version.txt")
)
$ErrorActionPreference = "Stop"
$repo = "rianalwis0v0-a11y/OpenDrop"
$manifestUrl = "https://github.com/$repo/releases/latest/download/index.json"
function Compare-SemVer([string]$A, [string]$B) {
    $coreA = [version](($A -split '-', 2)[0])
    $coreB = [version](($B -split '-', 2)[0])
    $coreCmp = $coreA.CompareTo($coreB)
    if ($coreCmp -ne 0) { return $coreCmp }
    $preA = if ($A.Contains("-")) { $A.Split("-", 2)[1].Split(".") } else { @() }
    $preB = if ($B.Contains("-")) { $B.Split("-", 2)[1].Split(".") } else { @() }
    if ($preA.Count -eq 0 -and $preB.Count -gt 0) { return 1 }
    if ($preA.Count -gt 0 -and $preB.Count -eq 0) { return -1 }
    for ($i = 0; $i -lt [Math]::Min($preA.Count, $preB.Count); $i++) {
        $na = 0L; $nb = 0L
        $aNum = [long]::TryParse($preA[$i], [ref]$na)
        $bNum = [long]::TryParse($preB[$i], [ref]$nb)
        if ($aNum -and $bNum) { $cmp = $na.CompareTo($nb) }
        elseif ($aNum) { $cmp = -1 }
        elseif ($bNum) { $cmp = 1 }
        else { $cmp = [string]::CompareOrdinal($preA[$i], $preB[$i]) }
        if ($cmp -ne 0) { return $cmp }
    }
    return $preA.Count.CompareTo($preB.Count)
}
$temp = Join-Path ([IO.Path]::GetTempPath()) ("opendrop-update-" + [Guid]::NewGuid())
New-Item -ItemType Directory -Force -Path $temp | Out-Null
try {
    $manifestPath = Join-Path $temp "index.json"
    Invoke-WebRequest -Uri $manifestUrl -OutFile $manifestPath -MaximumRedirection 5
    $manifest = Get-Content -Raw -LiteralPath $manifestPath | ConvertFrom-Json
    if ($manifest.schema_version -ne 1 -or $manifest.product -ne "OpenDrop") {
        throw "Unsupported update manifest."
    }
    $latest = [string]$manifest.version
    if ($latest -notmatch '^\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?$') { throw "Invalid release version." }
    $current = if (Test-Path -LiteralPath $VersionFile) { (Get-Content -Raw $VersionFile).Trim() } else { "0.0.0" }
    if ((Compare-SemVer $latest $current) -le 0) {
        Write-Output "Already current: $current"
        return
    }

    $assets = @($manifest.platforms.'windows-x86_64')
    $names = @("opendrop-windows-x86_64-driver.exe", "opendrop-windows-x86_64-controller.exe")
    foreach ($name in $names) {
        $asset = $assets | Where-Object { $_.name -eq $name } | Select-Object -First 1
        if ($null -eq $asset) { throw "Missing asset: $name" }
        if ($asset.url -notmatch '^https://github\.com/rianalwis0v0-a11y/OpenDrop/releases/download/') {
            throw "Rejected asset URL."
        }
        if ($asset.size -le 0 -or $asset.size -gt 268435456 -or $asset.sha256 -notmatch '^[0-9a-f]{64}$') {
            throw "Invalid asset metadata."
        }
        $download = Join-Path $temp $name
        Invoke-WebRequest -Uri $asset.url -OutFile $download -MaximumRedirection 5
        if ((Get-Item -LiteralPath $download).Length -ne [long]$asset.size) { throw "Size mismatch: $name" }
        $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $download).Hash.ToLowerInvariant()
        if ($hash -ne $asset.sha256) { throw "SHA-256 mismatch: $name" }
    }

    $deadline = (Get-Date).AddSeconds(120)
    while ((Get-Process opendrop-windows-x86_64-driver,opendrop-windows-x86_64-controller -ErrorAction SilentlyContinue) -and (Get-Date) -lt $deadline) {
        Start-Sleep -Seconds 2
    }
    if (Get-Process opendrop-driver,opendrop-controller -ErrorAction SilentlyContinue) {
        throw "OpenDrop is still running. Close it and retry; no binaries were replaced."
    }

    New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null
    $backup = Join-Path $temp "backup"
    New-Item -ItemType Directory -Force -Path $backup | Out-Null
    $installed = @()
    try {
        foreach ($name in $names) {
            $target = Join-Path $InstallDir $name
            if (Test-Path -LiteralPath $target) { Move-Item -LiteralPath $target -Destination (Join-Path $backup $name) }
            Move-Item -LiteralPath (Join-Path $temp $name) -Destination $target
            $installed += $name
        }
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $VersionFile) | Out-Null
        Set-Content -LiteralPath $VersionFile -Value $latest -NoNewline
    } catch {
        foreach ($name in $installed) {
            Remove-Item -LiteralPath (Join-Path $InstallDir $name) -Force -ErrorAction SilentlyContinue
        }
        foreach ($name in $names) {
            $old = Join-Path $backup $name
            if (Test-Path -LiteralPath $old) { Move-Item -LiteralPath $old -Destination (Join-Path $InstallDir $name) -Force }
        }
        throw
    }
    Write-Output "OpenDrop $latest installed in $InstallDir"
}
finally {
    Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
}
