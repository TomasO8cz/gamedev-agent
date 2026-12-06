<#
.SYNOPSIS
  CLAUDE OS - create a VirtualBox virtual machine for the CLAUDE OS ISO.
.DESCRIPTION
  Creates a new VM (it never changes or deletes an existing one):
    UEFI with Secure Boot, 4 CPUs, 8 GB RAM, VMSVGA graphics with 3D
    acceleration and 256 MB video memory, a 60 GB dynamically growing disk,
    NAT network, sound, USB 3.0, and the ISO in the optical drive.
  It touches nothing on the PC's own disks or boot settings: the virtual disk
  is a new file in VirtualBox's machine folder.
  Needs VirtualBox 7.0 or newer (VBoxManage).

  Run in PowerShell:
    powershell -ExecutionPolicy Bypass -File .\create-virtualbox-vm.ps1 -Iso C:\path\claude-os-0.9.0-full-amd64.iso
  Optional: -Name "CLAUDE OS" -MemoryMB 8192 -Cpus 4 -DiskGB 60 -NoSecureBoot
#>
param(
    [Parameter(Mandatory = $true)][string]$Iso,
    [string]$Name = 'CLAUDE OS',
    [int]$MemoryMB = 8192,
    [int]$Cpus = 4,
    [int]$DiskGB = 60,
    [switch]$NoSecureBoot
)
$ErrorActionPreference = 'Stop'

$vbm = (Get-Command VBoxManage.exe -ErrorAction SilentlyContinue).Source
if (-not $vbm) {
    foreach ($d in @("$env:ProgramFiles\Oracle\VirtualBox", "${env:ProgramFiles(x86)}\Oracle\VirtualBox")) {
        if (Test-Path "$d\VBoxManage.exe") { $vbm = "$d\VBoxManage.exe"; break }
    }
}
if (-not $vbm) { throw 'VBoxManage.exe not found. Install VirtualBox 7 from https://www.virtualbox.org/' }
if (-not (Test-Path $Iso)) { throw "ISO not found: $Iso" }
$Iso = (Resolve-Path $Iso).Path

function VBox { & $vbm @args; if ($LASTEXITCODE -ne 0) { throw "VBoxManage $($args -join ' ') failed ($LASTEXITCODE)" } }

$existing = & $vbm list vms
if ($existing -match [regex]::Escape("`"$Name`"")) { throw "A VM called '$Name' already exists. Choose another -Name; nothing was changed." }

$ver = (& $vbm --version).Trim()
Write-Host "VirtualBox $ver"
if ([int]($ver.Split('.')[0]) -lt 7) { throw 'VirtualBox 7.0 or newer is needed (UEFI Secure Boot, VMSVGA 3D).' }

Write-Host "Creating VM '$Name'..."
VBox createvm --name $Name --ostype Ubuntu_64 --register
VBox modifyvm $Name --firmware efi --memory $MemoryMB --cpus $Cpus `
    --graphicscontroller vmsvga --vram 256 --accelerate-3d on `
    --nic1 nat --audio-enabled on --audio-out on --usb-xhci on `
    --rtc-use-utc on --mouse usbtablet --clipboard-mode bidirectional

$folder = Split-Path ((& $vbm showvminfo $Name --machinereadable | Select-String '^CfgFile=').ToString().Split('=', 2)[1].Trim('"'))
$disk = Join-Path $folder "$Name.vdi"
VBox createmedium disk --filename $disk --size ($DiskGB * 1024) --format VDI --variant Standard
VBox storagectl $Name --name SATA --add sata --controller IntelAhci --portcount 2 --bootable on
VBox storageattach $Name --storagectl SATA --port 0 --device 0 --type hdd --medium $disk --nonrotational on --discard on
VBox storageattach $Name --storagectl SATA --port 1 --device 0 --type dvddrive --medium $Iso

if (-not $NoSecureBoot) {
    # Microsoft UEFI keys, as on a real PC: CLAUDE OS boots through the
    # Microsoft-signed shim and Ubuntu-signed GRUB and kernel.
    VBox modifynvram $Name inituefivarstore
    VBox modifynvram $Name enrollmssignatures
    VBox modifynvram $Name enrollorclpk
    VBox modifynvram $Name secureboot --enable
    Write-Host 'Secure Boot: on'
}

Write-Host ''
Write-Host "Done. Start it with:  VBoxManage startvm `"$Name`"   (or from the VirtualBox window)"
Write-Host 'In the boot menu choose "Try or Install CLAUDE OS". The installer icon is on the live desktop.'
