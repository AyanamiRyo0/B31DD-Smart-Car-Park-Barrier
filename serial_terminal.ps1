param([string]$Port = 'COM7', [int]$Baud = 9600, [int]$FontSize = 0, [string]$Title = '')
# Two-way serial terminal: shows every line from the board (and appends it to serial_log.txt),
# and sends each key you press to the board (o/c/s/r/h commands).
# Close this window before the next upload: it holds the COM port.
# -FontSize 28 makes the text big for screen recording (classic console window only; this window only).
Set-Location $PSScriptRoot
if (-not $Title) { $Title = "Serial Terminal $Port $Baud  (type o/c/s/r/h)" }
$Host.UI.RawUI.WindowTitle = $Title
if ($FontSize -gt 0) {
    try {
        Add-Type -Namespace Con -Name Font -MemberDefinition @'
[StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
public struct CONSOLE_FONT_INFOEX { public uint cbSize; public uint nFont; public short X; public short Y;
  public int FontFamily; public int FontWeight; [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string FaceName; }
[DllImport("kernel32.dll", SetLastError = true)] public static extern IntPtr GetStdHandle(int h);
[DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
public static extern bool SetCurrentConsoleFontEx(IntPtr h, bool max, ref CONSOLE_FONT_INFOEX f);
'@
        $f = New-Object Con.Font+CONSOLE_FONT_INFOEX
        $f.cbSize = [Runtime.InteropServices.Marshal]::SizeOf($f)
        $f.X = 0; $f.Y = [int16]$FontSize; $f.FontFamily = 54; $f.FontWeight = 400; $f.FaceName = 'Consolas'
        [void][Con.Font]::SetCurrentConsoleFontEx([Con.Font]::GetStdHandle(-11), $false, [ref]$f)
        $max = $Host.UI.RawUI.MaxPhysicalWindowSize
        $w = [Math]::Min(90, $max.Width); $hgt = [Math]::Min(22, $max.Height)
        $Host.UI.RawUI.BufferSize = New-Object Management.Automation.Host.Size ([Math]::Max($w, $Host.UI.RawUI.BufferSize.Width)), 3000
        $Host.UI.RawUI.WindowSize = New-Object Management.Automation.Host.Size $w, $hgt
    } catch { }
}
$log = Join-Path $PSScriptRoot 'serial_log.txt'
Set-Content $log '' -Encoding utf8
$sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, 'None', 8, 'One'
$sp.Open()
Write-Host "Connected to $Port @ $Baud. Type a command key: o=open c=close s=status r=reset h=help" -ForegroundColor Cyan
Write-Host "(close this window to release the port)" -ForegroundColor DarkGray
$pending = ''
try {
    while ($true) {
        $s = $sp.ReadExisting()
        if ($s) {
            $pending += $s
            while (($i = $pending.IndexOf("`n")) -ge 0) {
                $line = $pending.Substring(0, $i).TrimEnd("`r")
                $pending = $pending.Substring($i + 1)
                $stamp = (Get-Date).ToString('HH:mm:ss')
                Write-Host "[$stamp] $line" -ForegroundColor Green
                Add-Content $log "[$stamp] $line" -Encoding utf8
            }
        }
        while ([Console]::KeyAvailable) {
            $k = [Console]::ReadKey($true)
            if ($k.KeyChar -and [int]$k.KeyChar -ge 32) {
                $sp.Write([string]$k.KeyChar)
                $stamp = (Get-Date).ToString('HH:mm:ss')
                Write-Host "[$stamp] >> sent '$($k.KeyChar)'" -ForegroundColor Yellow
                Add-Content $log "[$stamp] >> sent '$($k.KeyChar)'" -Encoding utf8
            }
        }
        Start-Sleep -Milliseconds 30
    }
} finally { $sp.Close() }
