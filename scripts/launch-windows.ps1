[CmdletBinding()]
param([Parameter(ValueFromRemainingArguments = $true)][string[]]$ControllerArgs)
$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
& (Join-Path $scriptDir "update-windows.ps1")
if ($LASTEXITCODE -ne 0) { throw "OpenDrop update check failed; refusing to launch an unverified installation." }
$installDir = Join-Path $env:LOCALAPPDATA "OpenDrop\bin"
$controller = Join-Path $installDir "opendrop-windows-x86_64-controller.exe"
if (-not (Test-Path -LiteralPath $controller)) { throw "OpenDrop controller not found at $controller" }
& $controller @ControllerArgs
exit $LASTEXITCODE
