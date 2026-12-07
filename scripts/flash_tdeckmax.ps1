# Draftling variant: backs up the whole flash of the T-Deck MAX on COM33 (once), flashes this firmware and
# records the first 20 seconds of the USB console. Everything goes to scripts\flash_log.txt.
#   powershell -ExecutionPolicy Bypass -File scripts\flash_tdeckmax.ps1 [-NoBackup]
# No full-chip erase: it stalls on this device (SESSION_LOG_2026-10-04.md). pio's upload writes the bootloader
# at 0x0, the partition table at 0x8000, boot_app0 at 0xE000 (so app0 boots) and the app at 0x10000.
param([switch]$NoBackup, [string]$Port = "COM33")
$ErrorActionPreference = "Continue"
$root = Split-Path -Parent $PSScriptRoot
$log = Join-Path $PSScriptRoot "flash_log.txt"
$backupDir = Join-Path $root "backup"
$backup = Join-Path $backupDir "tdeckmax-full-before-draftling.bin"
Set-Content $log "=== flash start $(Get-Date -Format o) port=$Port ==="

# Nothing else may hold the port (a monitor, PuTTY).
$esptool = Join-Path $env:USERPROFILE ".platformio\packages\tool-esptoolpy\esptool.py"
$py = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\python.exe"
if (-not (Test-Path $py)) { $py = "python" }

if (-not $NoBackup -and -not (Test-Path $backup)) {
  New-Item -ItemType Directory -Force -Path $backupDir | Out-Null
  Add-Content $log "=== BACKUP: read 16 MB to $backup ==="
  & $py $esptool --chip esp32s3 --port $Port --baud 921600 --before default_reset --after no_reset read_flash 0 0x1000000 "$backup" *>> $log
  Add-Content $log "backup_exit=$LASTEXITCODE"
  if ($LASTEXITCODE -ne 0 -or -not (Test-Path $backup) -or (Get-Item $backup).Length -ne 16777216) {
    Add-Content $log "BACKUP FAILED: not flashing"
    exit 1
  }
  Start-Sleep -Seconds 2
}

Add-Content $log "=== UPLOAD ==="
Push-Location $root
pio run -e device -t upload --upload-port $Port *>> $log
$up = $LASTEXITCODE
Pop-Location
Add-Content $log "upload_exit=$up"
if ($up -ne 0) { exit 2 }

# The console: the port goes away while the device restarts and comes back.
Add-Content $log "=== CONSOLE (20 s) ==="
$sb = New-Object System.Text.StringBuilder
$deadline = (Get-Date).AddSeconds(30)
$opened = $false
while (-not $opened -and (Get-Date) -lt $deadline) {
  try {
    $sp = New-Object System.IO.Ports.SerialPort($Port, 115200)
    $sp.ReadTimeout = 300
    $sp.DtrEnable = $false; $sp.RtsEnable = $false
    $sp.Open(); $opened = $true
  } catch { Start-Sleep -Milliseconds 500 }
}
if ($opened) {
  $end = (Get-Date).AddSeconds(20)
  while ((Get-Date) -lt $end) {
    try { $c = $sp.ReadExisting(); if ($c) { [void]$sb.Append($c) } else { Start-Sleep -Milliseconds 80 } } catch { break }
  }
  $sp.Close()
}
Add-Content $log "opened=$opened"
Add-Content $log ($sb.ToString() -replace "[^\x20-\x7E`r`n]", " ")
Add-Content $log "=== DONE $(Get-Date -Format o) ==="
