# Draftling variant: strings, generated assets, checks and the device build, with every result in
# scripts\build_result.txt (written whole at the end, so a half-written file is never read).
$ErrorActionPreference = "Continue"
$env:PYTHONIOENCODING = "utf-8"
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $PSScriptRoot "build_result.txt"
$part = "$out.part"
Remove-Item $out, $part -ErrorAction SilentlyContinue
Push-Location $root
"=== start $(Get-Date -Format T)" | Set-Content $part
"=== import_epub" | Add-Content $part
python scripts\import_epub.py *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
"=== import_pdfjs" | Add-Content $part
python scripts\import_pdfjs.py *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
python scripts\add_preview_strings.py *>> $part
"=== strings" | Add-Content $part
python scripts\add_format_strings.py *>> $part
python scripts\add_memo_strings.py *>> $part
python scripts\add_web_strings.py *>> $part
python scripts\add_reader_strings.py *>> $part
python scripts\add_agenda_strings.py *>> $part
"=== gen_config" | Add-Content $part
python scripts\gen_config.py *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
"=== gen_web" | Add-Content $part
python scripts\gen_web.py *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
"=== gen_device_assets" | Add-Content $part
python scripts\gen_device_assets.py *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
"=== check_layers" | Add-Content $part
python scripts\check_layers.py *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
"=== check_i18n" | Add-Content $part
python scripts\check_i18n.py *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
python scripts\check_i18n.py --usage *>> $part
"exit=$LASTEXITCODE" | Add-Content $part
"=== build" | Add-Content $part
# A log of its own per run: a build still running (or stuck) elsewhere may hold an older log open.
$log = Join-Path $PSScriptRoot "build_full_$(Get-Date -Format yyyyMMdd_HHmmss).txt"
"log=$log" | Add-Content $part
pio run -e device *> $log
Copy-Item $log (Join-Path $PSScriptRoot "build_full.txt") -Force -ErrorAction SilentlyContinue
"build_exit=$LASTEXITCODE" | Add-Content $part
Select-String -Path $log -Pattern 'error|warning: |RAM:|Flash:|SUCCESS|FAILED' | Where-Object { $_.Line -notmatch 'SensorBHI260AP|pragma message' } | ForEach-Object { $_.Line } | Add-Content $part
"=== end $(Get-Date -Format T)" | Add-Content $part
Pop-Location
Move-Item $part $out -Force
