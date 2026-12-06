<#
.SYNOPSIS
  CLAUDE OS - read-only inspection of the Windows 11 development host.
.DESCRIPTION
  Collects CPU, RAM, GPU, storage, virtualisation and WSL2 information needed
  to plan builds and VM tests. It CHANGES NOTHING and needs no administrator
  rights. Output: claude-os-host-report.txt in the current directory.
  Run:  powershell -ExecutionPolicy Bypass -File .\inspect-windows.ps1
#>
$ErrorActionPreference = 'Continue'
$out = Join-Path (Get-Location) 'claude-os-host-report.txt'
$r = New-Object System.Collections.Generic.List[string]
function Add([string]$k, $v) { $r.Add(('{0,-32} {1}' -f $k, $v)) }
function Section([string]$t) { $r.Add(''); $r.Add("== $t") }

Section 'Operating system'
$os = Get-CimInstance Win32_OperatingSystem
Add 'Windows' "$($os.Caption) $($os.Version) build $($os.BuildNumber) ($($os.OSArchitecture))"

Section 'CPU'
foreach ($c in Get-CimInstance Win32_Processor) {
    Add 'Model' $c.Name.Trim()
    Add 'Cores / threads' "$($c.NumberOfCores) / $($c.NumberOfLogicalProcessors)"
    Add 'Virtualisation in firmware' $c.VirtualizationFirmwareEnabled
    Add 'SLAT' $c.SecondLevelAddressTranslationExtensions
}
Section 'Memory'
$mem = Get-CimInstance Win32_PhysicalMemory
Add 'Installed RAM' ('{0:N1} GB' -f (($mem | Measure-Object Capacity -Sum).Sum / 1GB))
foreach ($m in $mem) { Add '  module' ('{0:N0} GB @ {1} MT/s {2}' -f ($m.Capacity/1GB), $m.ConfiguredClockSpeed, $m.PartNumber.Trim()) }

Section 'GPU'
foreach ($g in Get-CimInstance Win32_VideoController) {
    Add 'Adapter' "$($g.Name) (driver $($g.DriverVersion))"
    Add '  current mode' "$($g.CurrentHorizontalResolution)x$($g.CurrentVerticalResolution) @ $($g.CurrentRefreshRate) Hz"
}
$smi = Get-Command nvidia-smi -ErrorAction SilentlyContinue
if ($smi) {
    $q = & nvidia-smi --query-gpu=name,driver_version,memory.total,vbios_version --format=csv,noheader 2>$null
    Add 'nvidia-smi' $q
}
Section 'Displays'
foreach ($m in Get-CimInstance -Namespace root\wmi WmiMonitorID -ErrorAction SilentlyContinue) {
    $name = ($m.UserFriendlyName | Where-Object { $_ -ne 0 } | ForEach-Object { [char]$_ }) -join ''
    Add 'Monitor' $name
}
Section 'Storage (fixed drives)'
foreach ($d in Get-CimInstance Win32_LogicalDisk -Filter 'DriveType=3') {
    Add $d.DeviceID ('{0:N0} GB free of {1:N0} GB' -f ($d.FreeSpace/1GB), ($d.Size/1GB))
}
foreach ($p in Get-PhysicalDisk -ErrorAction SilentlyContinue) {
    Add '  physical disk' "$($p.FriendlyName) $($p.MediaType) $([math]::Round($p.Size/1GB)) GB"
}
Section 'Virtualisation'
$ci = Get-ComputerInfo -Property HyperV*, DeviceGuard* -ErrorAction SilentlyContinue
if ($ci) {
    Add 'Hypervisor present' $ci.HyperVisorPresent
    Add 'VM monitor mode extensions' $ci.HyperVRequirementVMMonitorModeExtensions
    Add 'Virtualisation enabled in FW' $ci.HyperVRequirementVirtualizationFirmwareEnabled
}
foreach ($p in @("$env:ProgramFiles\Oracle\VirtualBox\VBoxManage.exe",
                 "${env:ProgramFiles(x86)}\VMware\VMware Workstation\vmware.exe",
                 "$env:ProgramFiles\VMware\VMware Workstation\vmware.exe")) {
    if (Test-Path $p) { Add 'Found' $p }
}
Section 'WSL'
$wsl = Get-Command wsl.exe -ErrorAction SilentlyContinue
if ($wsl) {
    $r.Add(((& wsl.exe --version) 2>&1 | Out-String).Replace("`0", '').Trim())
    $r.Add(((& wsl.exe --list --verbose) 2>&1 | Out-String).Replace("`0", '').Trim())
} else { Add 'WSL' 'not installed' }

$r | Set-Content -Encoding UTF8 $out
$r | ForEach-Object { Write-Output $_ }
Write-Output "`nReport written to $out"
