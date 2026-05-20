<# 
Windows Update Toggle Tool
Use in your own Windows VM. Run as Administrator.
#>

$ErrorActionPreference = "Stop"

$Services = @(
    "wuauserv",
    "bits",
    "UsoSvc",
    "WaaSMedicSvc"
)

function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Write-Header {
    Clear-Host
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host " Windows Update Toggle Tool" -ForegroundColor Cyan
    Write-Host " For your own VM / test environment" -ForegroundColor DarkCyan
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host ""
}

function Set-ServiceStartupSafe {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][ValidateSet("Automatic", "Manual", "Disabled")][string]$StartupType
    )

    $service = Get-Service -Name $Name -ErrorAction SilentlyContinue
    if (-not $service) {
        Write-Host "Skipped missing service: $Name" -ForegroundColor DarkYellow
        return
    }

    try {
        Set-Service -Name $Name -StartupType $StartupType
        Write-Host "Startup set to $StartupType`: $Name" -ForegroundColor Green
    }
    catch {
        Write-Host "Could not set startup type for $Name`: $($_.Exception.Message)" -ForegroundColor Yellow
    }
}

function Stop-ServiceSafe {
    param([Parameter(Mandatory = $true)][string]$Name)

    $service = Get-Service -Name $Name -ErrorAction SilentlyContinue
    if (-not $service) {
        return
    }

    try {
        if ($service.Status -ne "Stopped") {
            Stop-Service -Name $Name -Force -ErrorAction Stop
            Write-Host "Stopped service: $Name" -ForegroundColor Green
        }
    }
    catch {
        Write-Host "Could not stop $Name`: $($_.Exception.Message)" -ForegroundColor Yellow
    }
}

function Start-ServiceSafe {
    param([Parameter(Mandatory = $true)][string]$Name)

    $service = Get-Service -Name $Name -ErrorAction SilentlyContinue
    if (-not $service) {
        return
    }

    try {
        Start-Service -Name $Name -ErrorAction Stop
        Write-Host "Started service: $Name" -ForegroundColor Green
    }
    catch {
        Write-Host "Could not start $Name`: $($_.Exception.Message)" -ForegroundColor Yellow
    }
}

function Disable-WindowsUpdate {
    Write-Header
    Write-Host "Disabling Windows Update..." -ForegroundColor Cyan
    Write-Host ""

    foreach ($name in $Services) {
        Stop-ServiceSafe -Name $name
        Set-ServiceStartupSafe -Name $name -StartupType Disabled
    }

    $auPath = "HKLM:\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU"
    New-Item -Path $auPath -Force | Out-Null
    New-ItemProperty -Path $auPath -Name "NoAutoUpdate" -Value 1 -PropertyType DWord -Force | Out-Null
    New-ItemProperty -Path $auPath -Name "AUOptions" -Value 2 -PropertyType DWord -Force | Out-Null

    $uxPath = "HKLM:\SOFTWARE\Microsoft\WindowsUpdate\UX\Settings"
    New-Item -Path $uxPath -Force | Out-Null
    New-ItemProperty -Path $uxPath -Name "FlightSettingsMaxPauseDays" -Value 3650 -PropertyType DWord -Force | Out-Null
    New-ItemProperty -Path $uxPath -Name "PauseFeatureUpdatesStartTime" -Value ((Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")) -PropertyType String -Force | Out-Null
    New-ItemProperty -Path $uxPath -Name "PauseQualityUpdatesStartTime" -Value ((Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")) -PropertyType String -Force | Out-Null

    Write-Host ""
    Write-Host "Windows Update has been disabled for this VM as far as local policy/services allow." -ForegroundColor Green
    Write-Host "Restart the VM to make every setting settle." -ForegroundColor Yellow
}

function Enable-WindowsUpdate {
    Write-Header
    Write-Host "Restoring Windows Update..." -ForegroundColor Cyan
    Write-Host ""

    $startupDefaults = @{
        "wuauserv"     = "Manual"
        "bits"         = "Automatic"
        "UsoSvc"       = "Manual"
        "WaaSMedicSvc" = "Manual"
    }

    foreach ($name in $Services) {
        $startupType = $startupDefaults[$name]
        Set-ServiceStartupSafe -Name $name -StartupType $startupType
    }

    $auPath = "HKLM:\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU"
    if (Test-Path $auPath) {
        Remove-ItemProperty -Path $auPath -Name "NoAutoUpdate" -ErrorAction SilentlyContinue
        Remove-ItemProperty -Path $auPath -Name "AUOptions" -ErrorAction SilentlyContinue
        Write-Host "Removed local Windows Update policy overrides." -ForegroundColor Green
    }

    $uxPath = "HKLM:\SOFTWARE\Microsoft\WindowsUpdate\UX\Settings"
    if (Test-Path $uxPath) {
        "FlightSettingsMaxPauseDays",
        "PauseFeatureUpdatesStartTime",
        "PauseQualityUpdatesStartTime",
        "PauseFeatureUpdatesEndTime",
        "PauseQualityUpdatesEndTime" | ForEach-Object {
            Remove-ItemProperty -Path $uxPath -Name $_ -ErrorAction SilentlyContinue
        }
        Write-Host "Removed local pause settings." -ForegroundColor Green
    }

    Start-ServiceSafe -Name "bits"
    Start-ServiceSafe -Name "wuauserv"

    Write-Host ""
    Write-Host "Windows Update has been restored. Restart the VM if Windows Settings still shows stale state." -ForegroundColor Green
}

function Show-WindowsUpdateStatus {
    Write-Header
    Write-Host "Service status" -ForegroundColor Cyan
    Write-Host ""

    foreach ($name in $Services) {
        $service = Get-Service -Name $name -ErrorAction SilentlyContinue
        if ($service) {
            $startupType = (Get-CimInstance Win32_Service -Filter "Name='$name'").StartMode
            "{0,-15} {1,-10} Startup: {2}" -f $name, $service.Status, $startupType | Write-Host
        }
        else {
            "{0,-15} Missing" -f $name | Write-Host -ForegroundColor DarkYellow
        }
    }

    Write-Host ""
    Write-Host "Policy status" -ForegroundColor Cyan
    $auPath = "HKLM:\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate\AU"
    if (Test-Path $auPath) {
        $policy = Get-ItemProperty -Path $auPath
        Write-Host "NoAutoUpdate: $($policy.NoAutoUpdate)"
        Write-Host "AUOptions:     $($policy.AUOptions)"
    }
    else {
        Write-Host "No local Windows Update policy override found."
    }
}

function Wait-ForKey {
    Write-Host ""
    Read-Host "Press Enter to continue"
}

if (-not (Test-Administrator)) {
    Write-Host "Please run this tool as Administrator." -ForegroundColor Red
    Write-Host "Tip: right-click Run-WindowsUpdateTool.bat and choose 'Run as administrator'." -ForegroundColor Yellow
    exit 1
}

while ($true) {
    Write-Header
    Write-Host "1. One-click disable Windows Update" -ForegroundColor White
    Write-Host "2. Restore Windows Update" -ForegroundColor White
    Write-Host "3. Show current status" -ForegroundColor White
    Write-Host "4. Exit" -ForegroundColor White
    Write-Host ""

    $choice = Read-Host "Select an option"

    switch ($choice) {
        "1" {
            Disable-WindowsUpdate
            Wait-ForKey
        }
        "2" {
            Enable-WindowsUpdate
            Wait-ForKey
        }
        "3" {
            Show-WindowsUpdateStatus
            Wait-ForKey
        }
        "4" {
            break
        }
        default {
            Write-Host "Invalid option." -ForegroundColor Yellow
            Start-Sleep -Seconds 1
        }
    }
}
