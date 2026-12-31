# Does the wallpaper really show behind the desktop icons, on every display? The other tests only draw in ordinary windows.
# Quit Vigil first, then: powershell -ExecutionPolicy Bypass -File windows/tests/desktop_test.ps1 [-Vigil <path to Vigil.exe>]
param([string]$Vigil = "$PSScriptRoot\..\out\Vigil.exe", [string]$Pictures = "")
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @'
using System; using System.Runtime.InteropServices;
public class Desk {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint flags);
    [DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(IntPtr c);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, IntPtr t);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowExW(IntPtr p, IntPtr a, string c, IntPtr t);
    [DllImport("user32.dll")] public static extern IntPtr GetWindowLongPtrW(IntPtr h, int idx);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr l);
    public static IntPtr Target() {
        IntPtr pm = FindWindowW("Progman", IntPtr.Zero);
        if (pm == IntPtr.Zero) return IntPtr.Zero;
        if ((GetWindowLongPtrW(pm, -20).ToInt64() & 0x00200000L) != 0) return pm;
        IntPtr worker = IntPtr.Zero;
        EnumWindows((h, l) => {
            if (FindWindowExW(h, IntPtr.Zero, "SHELLDLL_DefView", IntPtr.Zero) != IntPtr.Zero) {
                worker = FindWindowExW(IntPtr.Zero, h, "WorkerW", IntPtr.Zero);
            }
            return true;
        }, IntPtr.Zero);
        return worker != IntPtr.Zero ? worker : pm;
    }
}
'@
[void][Desk]::SetProcessDpiAwarenessContext([IntPtr](-4)) # real pixels
$all = [Windows.Forms.SystemInformation]::VirtualScreen
function Get-Desktop { # what Windows composes for the desktop, even with other windows in front of it
    $b = New-Object Drawing.Bitmap $all.Width, $all.Height; $g = [Drawing.Graphics]::FromImage($b); $dc = $g.GetHdc()
    [void][Desk]::PrintWindow([Desk]::Target(), $dc, 2); $g.ReleaseHdc($dc); $g.Dispose(); $b
}
$set = Join-Path $env:TEMP "vigil-desktop-test.json"; '{"app":{"cover":2,"battery":2}}' | Set-Content $set -Encoding ascii
$before = Get-Desktop; $p = Start-Process -FilePath $Vigil -ArgumentList @("--test-mode", "--background", ('--settings="{0}"' -f $set)) -PassThru
try { Start-Sleep 8; $after = Get-Desktop } finally { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue; Remove-Item $set -ErrorAction SilentlyContinue }
if ($Pictures) { $before.Save("$Pictures-before.png"); $after.Save("$Pictures-after.png") }
$bad = 0
foreach ($s in [Windows.Forms.Screen]::AllScreens) {
    $n = 0; $diff = 0; $r = $s.Bounds
    for ($y = $r.Top + 20; $y -lt $r.Bottom - 20; $y += 40) { for ($x = $r.Left + 20; $x -lt $r.Right - 20; $x += 40) {
        $a = $before.GetPixel($x - $all.X, $y - $all.Y); $c = $after.GetPixel($x - $all.X, $y - $all.Y); $n++
        if ([Math]::Abs($a.R - $c.R) + [Math]::Abs($a.G - $c.G) + [Math]::Abs($a.B - $c.B) -gt 24) { $diff++ } } }
    $ok = $diff / $n -gt .5; if (-not $ok) { $bad++ }
    "{0} {1} {2}x{3}: {4:P0} of the desktop changed" -f ($(if ($ok) { "ok  " } else { "FAIL" })), $s.DeviceName, $r.Width, $r.Height, ($diff / $n)
}
"$bad failed"; exit $bad
