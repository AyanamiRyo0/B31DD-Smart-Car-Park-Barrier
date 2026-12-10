param([string]$Port = 'COM7')
# Upload parking_gate.hex to the board (retries at 57600 if 115200 fails). Log: upload_log.txt
Set-Location $PSScriptRoot
$Host.UI.RawUI.WindowTitle = "Upload parking_gate.hex -> $Port"
$avrdude = 'D:\B31DD-Lab\Software\AVRDUDE-8.3\avrdude.exe'
$log = Join-Path $PSScriptRoot 'upload_log.txt'
Set-Content $log '' -Encoding utf8
foreach ($baud in 115200, 57600) {
    $line = "=== avrdude -c arduino -p m328p -P $Port -b $baud -U flash:w:parking_gate.hex:i ==="
    Write-Host $line -ForegroundColor Cyan; Add-Content $log $line -Encoding utf8
    & $avrdude -c arduino -p m328p -P $Port -b $baud -U flash:w:parking_gate.hex:i 2>&1 |
        ForEach-Object { "$_" } | ForEach-Object { Write-Host $_; Add-Content $log $_ -Encoding utf8 }
    $code = $LASTEXITCODE
    Add-Content $log "EXIT=$code" -Encoding utf8
    if ($code -eq 0) { Write-Host "Upload OK" -ForegroundColor Green; break }
    Write-Host "Upload failed at $baud (exit $code)" -ForegroundColor Red
}
Add-Content $log 'DONE' -Encoding utf8
