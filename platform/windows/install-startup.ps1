$ErrorActionPreference = "Stop"

$exe = Join-Path $PSScriptRoot "..\..\build\Release\opendrop-driver.exe"
if (-not (Test-Path $exe)) {
    $exe = Join-Path $PSScriptRoot "..\..\build\opendrop-driver.exe"
}
if (-not (Test-Path $exe)) {
    throw "opendrop-driver.exe not found. Build or extract OpenDrop first."
}

$exe = (Resolve-Path $exe).Path
$action = New-ScheduledTaskAction -Execute $exe -Argument "--service"
$trigger = New-ScheduledTaskTrigger -AtLogOn -User "$env:USERDOMAIN\$env:USERNAME"
$settings = New-ScheduledTaskSettingsSet -RestartCount 10 -RestartInterval (New-TimeSpan -Minutes 1) -ExecutionTimeLimit ([TimeSpan]::Zero)
$principal = New-ScheduledTaskPrincipal -UserId "$env:USERDOMAIN\$env:USERNAME" -LogonType Interactive -RunLevel Limited

Register-ScheduledTask -TaskName "OpenDrop" -Action $action -Trigger $trigger -Settings $settings -Principal $principal -Description "Starts the OpenDrop user-space service at user sign-in." -Force | Out-Null
Write-Host "OpenDrop startup task installed for the current user."
