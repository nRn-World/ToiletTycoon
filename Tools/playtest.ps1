# Launches the game, clicks START, waits, and saves screenshots of ONLY the game window to $env:TEMP\tt_*.png.
param([int]$Wait = 25, [switch]$Fresh, [string]$Clicks = '', [switch]$Packaged)
$proj = "D:\APPS By nRn World\Games\ToiletTycoonUE"
if ($Fresh) { Remove-Item "$proj\Saved\SaveGames\TTProgress.sav" -ErrorAction SilentlyContinue }
if ($Packaged) { Start-Process "$proj\Packaged\Windows\ToiletTycoon.exe" -ArgumentList '-windowed','-ResX=1280','-ResY=720','-WinX=60','-WinY=60' }
else { Start-Process "C:\UnrealEngine\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList "`"$proj\ToiletTycoon.uproject`"",'-game','-windowed','-ResX=1280','-ResY=720','-WinX=60','-WinY=60',"-abslog=`"$proj\run.log`"",'-nosplash' }
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class PT { [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r); [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x,int y,int cx,int cy,uint f); [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h); [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c); [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f,uint x,uint y,uint d,UIntPtr e); public struct RECT{public int L,T,R,B;} }
"@
$p = $null
for ($i = 0; $i -lt 60 -and -not $p; $i++) { Start-Sleep 2; $p = Get-Process UnrealEditor,ToiletTycoon-Win64-Shipping -ErrorAction SilentlyContinue | ? { $_.MainWindowTitle -like 'ToiletTycoon*' } | Select -First 1 }
Start-Sleep 12
if (-not $p) { "game window not found - no screenshots taken"; return }
[PT]::ShowWindow($p.MainWindowHandle, 9) | Out-Null; [PT]::SetWindowPos($p.MainWindowHandle, [IntPtr](-1), 60, 60, 0, 0, 1) | Out-Null; [PT]::SetForegroundWindow($p.MainWindowHandle) | Out-Null; Start-Sleep 2
$r = New-Object PT+RECT; [PT]::GetWindowRect($p.MainWindowHandle, [ref]$r) | Out-Null
function Snap($n) { $b = New-Object System.Drawing.Bitmap ($r.R-$r.L), ($r.B-$r.T); $g = [System.Drawing.Graphics]::FromImage($b); $g.CopyFromScreen($r.L, $r.T, 0, 0, $b.Size); $b.Save("$env:TEMP\tt_$n.png") }
Snap 'title'
$cx = $r.L + [int](($r.R-$r.L)/2); $cy = $r.T + 31 + [int](0.55*(($r.B-$r.T)-31)) + 32
[PT]::SetCursorPos($cx, $cy) | Out-Null; Start-Sleep -Milliseconds 300
[PT]::mouse_event(2,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 150; [PT]::mouse_event(4,0,0,0,[UIntPtr]::Zero)
Start-Sleep $Wait; Snap 'play1'
if ($Clicks) { $i = 0; foreach ($c in $Clicks.Split(';')) { $xy = $c.Split(','); [PT]::SetCursorPos($r.L + [int]$xy[0], $r.T + [int]$xy[1]) | Out-Null; Start-Sleep -Milliseconds 300; [PT]::mouse_event(2,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 1200; [PT]::mouse_event(4,0,0,0,[UIntPtr]::Zero); Start-Sleep 5; Snap ('click' + $i); $i++ } }
Start-Sleep 10; Snap 'play2'
"done"
