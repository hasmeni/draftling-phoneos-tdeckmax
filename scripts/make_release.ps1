# Draftling variant: the images for a GitHub release.
#
#   powershell -ExecutionPolicy Bypass -File scripts\make_release.ps1 -Version 0.1.0
#
# 1. generates strings, web page and assets and runs the checks (scripts\_build_and_check.ps1 does the same for the
#    device build; here only what the release build needs),
# 2. builds `pio run -e release`: the firmware without the motion sensor, so without Bosch's BHI260AP image,
# 3. refuses to go on if a symbol of that image is in the firmware anyway,
# 4. writes to release\:
#      draftling-phoneos-tdeckmax-v<version>.bin          the app alone, flashed at 0x10000 (an update)
#      draftling-phoneos-tdeckmax-v<version>-merged.bin   bootloader, partition table, boot_app0 and app, at 0x0
#      SHA256SUMS.txt and RELEASE_NOTES.md (copied from docs\RELEASE_NOTES_TEMPLATE.md with the version filled in)
param(
  [Parameter(Mandatory = $true)][string]$Version
)
$ErrorActionPreference = "Stop"
$env:PYTHONIOENCODING = "utf-8"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

if ($Version -notmatch '^[0-9]+\.[0-9]+\.[0-9]+([-.][A-Za-z0-9]+)?$') { throw "Version like 0.1.0 expected, got '$Version'" }
$name = "draftling-phoneos-tdeckmax-v$Version"
$pio = Join-Path $env:USERPROFILE ".platformio"
$penvPython = Join-Path $pio "penv\Scripts\python.exe"
if (-not (Test-Path $penvPython)) { $penvPython = "python" }

function Step($text) { Write-Host ""; Write-Host "=== $text" -ForegroundColor Cyan }
function Run($exe, [string[]]$arguments) {
  & $exe @arguments
  if ($LASTEXITCODE -ne 0) { throw "$exe $($arguments -join ' ') failed (exit $LASTEXITCODE)" }
}

Step "generated files and checks"
foreach ($s in "import_epub", "import_pdfjs", "add_format_strings", "add_memo_strings", "add_web_strings",
               "add_reader_strings", "add_agenda_strings", "add_preview_strings", "gen_config", "gen_web",
               "gen_device_assets", "check_layers", "check_i18n") {
  Run "python" @("scripts\$s.py")
}

Step "build (pio run -e release)"
Run "pio" @("run", "-e", "release")

$build = Join-Path $root ".pio\build\release"
$elf = Join-Path $build "firmware.elf"
$app = Join-Path $build "firmware.bin"
$bootloader = Join-Path $build "bootloader.bin"
$partitions = Join-Path $build "partitions.bin"
$bootApp0 = Join-Path $pio "packages\framework-arduinoespressif32\tools\partitions\boot_app0.bin"
foreach ($f in $elf, $app, $bootloader, $partitions, $bootApp0) { if (-not (Test-Path $f)) { throw "missing: $f" } }

Step "check: no Bosch firmware image in the firmware"
$nm = Join-Path $pio "packages\toolchain-xtensa-esp32s3\bin\xtensa-esp32s3-elf-nm.exe"
if (-not (Test-Path $nm)) { throw "missing: $nm" }
$symbols = & $nm -C $elf
if ($LASTEXITCODE -ne 0) { throw "nm failed" }
$bosch = $symbols | Select-String -Pattern 'bosch_firmware|bhi260ap.*fw|BHI260AP_.*_FW|shuttle_bhi260' -CaseSensitive:$false
if ($bosch) {
  $bosch | Select-Object -First 10 | ForEach-Object { Write-Host "  $($_.Line)" -ForegroundColor Red }
  throw "The firmware contains Bosch's BHI260AP image. Not packaged."
}
Write-Host "  none found"

Step "esptool"
$esptool = Get-ChildItem (Join-Path $pio "packages") -Directory -Filter "tool-esptoolpy@1.40501*" | Select-Object -First 1
if (-not $esptool) { $esptool = Get-Item (Join-Path $pio "packages\tool-esptoolpy") }
$esptoolPy = Join-Path $esptool.FullName "esptool.py"
if (-not (Test-Path $esptoolPy)) { throw "missing: $esptoolPy" }
Write-Host "  $esptoolPy"

Step "images"
$out = Join-Path $root "release"
New-Item -ItemType Directory -Force $out | Out-Null
$appOut = Join-Path $out "$name.bin"
$mergedOut = Join-Path $out "$name-merged.bin"
Copy-Item $app $appOut -Force
# The layout of default_16MB.csv and of the Arduino core for the ESP32-S3: bootloader at 0x0, partition table at
# 0x8000, the OTA selector (boot_app0) at 0xe000, the app at 0x10000. DIO, 80 MHz, 16 MB, as platformio.ini builds it.
Run $penvPython @($esptoolPy, "--chip", "esp32s3", "merge_bin", "-o", $mergedOut,
                  "--flash_mode", "dio", "--flash_freq", "80m", "--flash_size", "16MB",
                  "0x0", $bootloader, "0x8000", $partitions, "0xe000", $bootApp0, "0x10000", $app)

$sums = foreach ($f in $appOut, $mergedOut) {
  "$((Get-FileHash -Algorithm SHA256 $f).Hash.ToLower())  $(Split-Path -Leaf $f)"
}
$sums | Set-Content -Encoding ascii (Join-Path $out "SHA256SUMS.txt")

$template = Join-Path $root "docs\RELEASE_NOTES_TEMPLATE.md"
if (Test-Path $template) {
  (Get-Content -Raw -Encoding utf8 $template).Replace("{version}", $Version).Replace("{name}", $name) |
    Set-Content -Encoding utf8 (Join-Path $out "RELEASE_NOTES.md")
}

Step "done"
Get-ChildItem $out | ForEach-Object { Write-Host ("  {0,-55} {1,10:N0} bytes" -f $_.Name, $_.Length) }
Write-Host ""
Write-Host "Upload the two .bin files and SHA256SUMS.txt to the GitHub release; RELEASE_NOTES.md is its text."
