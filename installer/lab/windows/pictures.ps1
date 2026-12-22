# Walks through a finished Windows installer and its uninstaller as a user does, and takes a picture of every page.
# For GitHub's machines only.   pictures.ps1 -Setup <the installer> -Synth <folder with synth.ini> -Out <folder for the pictures> [-Scale 100|125|150...]
# It counts the clicks from the first page to the finished install and fails above five.
param([Parameter(Mandatory)][string]$Setup, [Parameter(Mandatory)][string]$Synth, [Parameter(Mandatory)][string]$Out, [int]$Scale = 100)
$ErrorActionPreference = 'Stop'
if (!$env:GITHUB_ACTIONS) { throw 'Only for a GitHub machine: this installs and removes things in Program Files.' }
$Setup = (Resolve-Path $Setup).Path; $Name = (Get-Content "$Synth\synth.ini" | Where-Object { $_ -match '^Name=' }).Substring(5); New-Item -ItemType Directory -Force $Out | Out-Null; $Out = (Resolve-Path $Out).Path
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Text;
public static class Win {
    delegate bool Each(IntPtr w, IntPtr p);
    [DllImport("user32")] static extern bool EnumWindows(Each e, IntPtr p);
    [DllImport("user32")] static extern bool EnumChildWindows(IntPtr w, Each e, IntPtr p);
    [DllImport("user32", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr w, StringBuilder s, int n);
    [DllImport("user32", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr w, StringBuilder s, int n);
    [DllImport("user32")] static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32")] static extern bool SetProcessDpiAwarenessContext(IntPtr c);
    [DllImport("dwmapi")] static extern int DwmGetWindowAttribute(IntPtr w, int a, out Rect r, int n);
    [DllImport("user32")] static extern bool SetForegroundWindow(IntPtr w);
    [DllImport("user32")] static extern bool PostMessage(IntPtr w, int m, IntPtr a, IntPtr b);
    [DllImport("user32")] public static extern uint GetDpiForWindow(IntPtr w);
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int L, T, R, B; }
    public static void Sharp() { SetProcessDpiAwarenessContext((IntPtr)(-4)); }
    static string Text(IntPtr w) { var s = new StringBuilder(2000); GetWindowText(w, s, 2000); return s.ToString(); }
    static string Kind(IntPtr w) { var s = new StringBuilder(200); GetClassName(w, s, 200); return s.ToString(); }
    public static IntPtr Find(string title, string kind) { IntPtr f = IntPtr.Zero; EnumWindows((w, p) => { if (IsWindowVisible(w) && Text(w).StartsWith(title) && (kind == "" || Kind(w) == kind)) { f = w; return false; } return true; }, IntPtr.Zero); return f; }
    public static List<string> Tops() { var l = new List<string>(); EnumWindows((w, p) => { if (IsWindowVisible(w) && Text(w) != "") l.Add(Kind(w) + ": " + Text(w)); return true; }, IntPtr.Zero); return l; }
    public static List<string> Words(IntPtr top) { var l = new List<string>(); EnumChildWindows(top, (w, p) => { if (IsWindowVisible(w) && Text(w) != "") l.Add(Kind(w) + ": " + Text(w)); return true; }, IntPtr.Zero); return l; }
    public static bool Press(IntPtr top, string caption) { bool done = false; EnumChildWindows(top, (w, p) => { if (IsWindowVisible(w) && Text(w).Replace("&", "") == caption) { PostMessage(w, 0xF5, IntPtr.Zero, IntPtr.Zero); done = true; return false; } return true; }, IntPtr.Zero); return done; }
    public static Rect Bounds(IntPtr w) { SetForegroundWindow(w); Rect r; DwmGetWindowAttribute(w, 9, out r, 16); return r; }
    // The size of everything on the screen, as in Settings > Display > Scale. Windows has no documented call for it
    [StructLayout(LayoutKind.Sequential, Pack = 4)] struct Header { public int type, size; public long adapter; public uint id; }
    [StructLayout(LayoutKind.Sequential, Pack = 4)] struct Get { public Header h; public int min, cur, max; }
    [StructLayout(LayoutKind.Sequential, Pack = 4)] struct Set { public Header h; public int rel; }
    [StructLayout(LayoutKind.Sequential, Pack = 4)] struct PathInfo { public long srcAdapter; public uint srcId, srcMode, srcStatus; public long dstAdapter; public uint dstId, dstMode, tech, rot, scal, refN, refD, order; public int avail; public uint dstStatus, flags; }
    [DllImport("user32")] static extern int GetDisplayConfigBufferSizes(uint f, out uint p, out uint m);
    [DllImport("user32")] static extern int QueryDisplayConfig(uint f, ref uint p, [Out] PathInfo[] paths, ref uint m, IntPtr modes, IntPtr topology);
    [DllImport("user32")] static extern int DisplayConfigGetDeviceInfo(ref Get g);
    [DllImport("user32")] static extern int DisplayConfigSetDeviceInfo(ref Set s);
    // The largest picture the screen can show: Windows allows a large scale only on a large screen
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)] struct Mode { [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dev; public short sv, dv, size, extra; public int fields, x, y, orient, fixedOut; public short c, d, yres, tt, col; [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string form; public short log; public int bits, w, h, flags, freq, a, b, e, f, g, i, j, k; }
    [DllImport("user32", CharSet = CharSet.Unicode)] static extern bool EnumDisplaySettingsW(string dev, int n, ref Mode m);
    [DllImport("user32", CharSet = CharSet.Unicode)] static extern int ChangeDisplaySettingsW(ref Mode m, int flags);
    public static string Largest() { var best = new Mode(); var m = new Mode(); m.size = (short)Marshal.SizeOf(m); for (int n = 0; EnumDisplaySettingsW(null, n, ref m); n++) if (m.w <= 1920 && m.w * m.h > best.w * best.h) best = m; return best.w + " x " + best.h + ": " + ChangeDisplaySettingsW(ref best, 0); }
    public static string Scale(int percent) {
        int[] steps = { 100, 125, 150, 175, 200, 225, 250, 300, 350, 400, 450, 500 };
        uint np, nm; GetDisplayConfigBufferSizes(2, out np, out nm); var p = new PathInfo[np]; IntPtr m = Marshal.AllocHGlobal((int)nm * 64); int e = QueryDisplayConfig(2, ref np, p, ref nm, m, IntPtr.Zero); if (e != 0) return "QueryDisplayConfig " + e;
        var g = new Get(); g.h.type = -3; g.h.size = Marshal.SizeOf(g); g.h.adapter = p[0].srcAdapter; g.h.id = p[0].srcId; e = DisplayConfigGetDeviceInfo(ref g); if (e != 0) return "get " + e;
        var s = new Set(); s.h = g.h; s.h.type = -4; s.h.size = Marshal.SizeOf(s); s.rel = Array.IndexOf(steps, percent) + g.min; int f = DisplayConfigSetDeviceInfo(ref s);
        return "recommended " + steps[-g.min] + " %, allowed up to " + steps[g.max - g.min] + " %, set to " + percent + " %: " + f;
    }
}
'@
[Win]::Sharp(); "screen $([Win]::Largest())"; Start-Sleep 1; "scale: $([Win]::Scale($Scale))"; Start-Sleep 3
$script:shot = 0; $script:clicks = 0
function Wait-Window([string]$title, [string]$kind = '') { for ($i = 0; $i -lt 120; $i++) { $w = [Win]::Find($title, $kind); if ($w -ne 0) { return $w }; Start-Sleep -Milliseconds 250 }; throw "no window: $title" }
function Picture([IntPtr]$w, [string]$what) { $r = [Win]::Bounds($w); Start-Sleep -Milliseconds 400; $b = [Drawing.Bitmap]::new($r.R - $r.L, $r.B - $r.T); $g = [Drawing.Graphics]::FromImage($b); $g.CopyFromScreen($r.L, $r.T, 0, 0, $b.Size); $script:shot++; $b.Save("$Out\$Scale-$($script:shot)-$what.png"); $g.Dispose(); $b.Dispose(); "picture $($script:shot) $what, $($r.R - $r.L) x $($r.B - $r.T), $([Win]::GetDpiForWindow($w)) dpi"; [Win]::Words($w) | ForEach-Object { "    $($_ -replace '\s+', ' ')" } }
function Press([IntPtr]$w, [string]$caption) { if (![Win]::Press($w, $caption)) { throw "no button: $caption" }; $script:clicks++ }

function Screen([string]$what) { Add-Type -AssemblyName System.Windows.Forms; $r = [Windows.Forms.Screen]::PrimaryScreen.Bounds; $b = [Drawing.Bitmap]::new($r.Width, $r.Height); [Drawing.Graphics]::FromImage($b).CopyFromScreen(0, 0, 0, 0, $b.Size); $b.Save("$Out\$Scale-$what.png"); $b.Dispose() }
trap { "stopped: $_"; [Win]::Tops() | ForEach-Object { "    on the screen: $_" }; Screen 'stopped'; Get-Process | Where-Object { $_.Path -and ($_.Path -eq $Setup -or $_.Name -eq [IO.Path]::GetFileNameWithoutExtension($Setup)) } | ForEach-Object { $_.Kill($true) }; exit 1 }

foreach ($v in '2025', '2026') { New-Item -ItemType Directory -Force "$env:ProgramFiles\Image-Line\FL Studio $v\Plugins\Fruity\Generators" | Out-Null; Set-Content "$env:ProgramFiles\Image-Line\FL Studio $v\FL64.exe" 'stand-in' }
$p = Start-Process $Setup -PassThru; $w = Wait-Window "$Name" 'TWizardForm'; Start-Sleep 1; Picture $w 'choices'
Press $w 'Browse for another FL Studio...'; $script:clicks--; Start-Sleep 2; $d = Wait-Window 'Choose the folder'; Picture $d 'browse'; $null = [Win]::Press($d, 'Cancel'); Start-Sleep 1
Press $w 'Install'; Start-Sleep -Milliseconds 700; Picture $w 'installing'
for ($i = 0; $i -lt 240 -and !([Win]::Words($w) -match 'Finish'); $i++) { Start-Sleep -Milliseconds 250 }; Start-Sleep 1; Picture $w 'finished'
Press $w 'Finish'; $p.WaitForExit(); "exit code $($p.ExitCode), $($script:clicks) clicks from the first page to the end"; if ($p.ExitCode -ne 0 -or $script:clicks -gt 5) { exit 1 }

$dll = (Get-ChildItem "$env:ProgramFiles\Image-Line\FL Studio 2026\Plugins\Fruity\Generators\$Name" -Filter *.dll)[0].FullName; $held = [IO.File]::Open($dll, 'Open', 'Read', 'Read')
$p = Start-Process $Setup -PassThru; $w = Wait-Window "$Name" 'TWizardForm'; Start-Sleep 1; $null = [Win]::Press($w, 'Install'); Start-Sleep 2; $m = Wait-Window "$Name" 'TTaskDialogForm'; Picture $m 'in-use'; $held.Dispose(); $null = [Win]::Press($m, 'Cancel'); Start-Sleep 1; $null = [Win]::Press($w, 'Cancel'); $null = $p.WaitForExit(20000)

$p = Start-Process "$env:ProgramFiles\$Name\unins000.exe" -PassThru; $w = Wait-Window "Remove $Name"; Start-Sleep 1; Picture $w 'remove'; $null = [Win]::Press($w, 'Yes'); Start-Sleep 4; $w = Wait-Window "Remove $Name"; Picture $w 'removed'; $null = [Win]::Press($w, 'OK'); Start-Sleep 1
exit 0
