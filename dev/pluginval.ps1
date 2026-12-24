# The VST3 in pluginval many times on a real Windows, for a crash that comes once in many runs: pwsh dev/pluginval.ps1 <TapparSAW.vst3> <rounds> [first seed] [how many at once], after bash dev/pluginval.sh Windows <TapparSAW.vst3> fetch.
# Of each crash it prints Windows' own line about it, and by Microsoft's debugger where every thread was, with our names and lines if the VST3 was built with -DNAMES=ON. build.yml's looks "pluginval 48", "walls pluginval 24 100 2".
param([Parameter(Mandatory)][string]$Plugin, [int]$Rounds = 24, [int]$First = 1, [int]$AtOnce = 4)
$plug = (Resolve-Path $Plugin).Path; Set-Location pluginval; $here = $pwd.Path; New-Item dumps, try -ItemType Directory -Force | Out-Null
$wer = 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting'; $one = "$wer\LocalDumps\pluginval.exe"; New-Item $one -Force | Out-Null # Windows keeps the memory of a program that crashes
Set-ItemProperty $wer Disabled 0 -Type DWord; Set-ItemProperty $one DumpFolder "$here\dumps"; Set-ItemProperty $one DumpType 2 -Type DWord; Set-ItemProperty $one DumpCount 50 -Type DWord
$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe"; function crashes($since) { Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error'; StartTime = $since } -ErrorAction Ignore | ForEach-Object Message }
# Does the net hold? A program of the same name that ends itself on purpose
$start = Get-Date; powershell.exe -NoProfile -Command "Add-Type -OutputAssembly try\pluginval.exe -OutputType ConsoleApplication -TypeDefinition 'class P { static void Main() { System.Environment.FailFast(`"on purpose`"); } }'"; & try\pluginval.exe *> $null
for ($i = 0; $i -lt 20 -and !(Get-ChildItem dumps); ++$i) { Start-Sleep 1 }
"a crash on purpose: $(@(Get-ChildItem dumps).Count) picture of its memory, $(@(crashes $start).Count) line in the log of Windows, debugger $(if (Test-Path $cdb) { 'there' } else { 'missing' })"; Get-ChildItem dumps | Remove-Item
$start = Get-Date
$runs = $First..($First + $Rounds - 1) | ForEach-Object -ThrottleLimit $AtOnce -Parallel {
    $t = Get-Date; $log = "$using:here\log$_.txt"
    $p = Start-Process "$using:here\pluginval.exe" "--strictness-level 10 --random-seed $_ --timeout-ms 120000 --verbose --validate `"$using:plug`"" -PassThru -NoNewWindow -RedirectStandardOutput $log -RedirectStandardError "$log.err"
    $null = $p.Handle; $p.WaitForExit()
    [pscustomobject]@{ seed = $_; code = $p.ExitCode; groups = @(Select-String '^Completed tests in' $log).Count; seconds = [int]((Get-Date) - $t).TotalSeconds; last = (Get-Content $log -Tail 6) -join "`n    " }
}
$bad = @($runs | Where-Object code -ne 0); "$Rounds runs of pluginval, $AtOnce at once, in $([int]((Get-Date) - $start).TotalSeconds) s, $($runs[0].groups) groups of tests each, $($bad.Count) ended badly"
foreach ($r in $bad) { $code = '{0:X8}' -f $r.code; "seed $($r.seed): ended with $code after $($r.groups) groups and $($r.seconds) s, its last words:`n    $($r.last)" }
if (!$bad) { exit 0 }
Start-Sleep 5; crashes $start; if (!(Test-Path $cdb)) { exit 1 }
foreach ($d in Get-ChildItem dumps -Filter *.dmp | Select-Object -First 5) { "=== $($d.Name), $([int]($d.Length / 1MB)) MB"; & $cdb -z $d.FullName -y 'srv*C:\symbols*https://msdl.microsoft.com/download/symbols' -lines -c '.ecxr; kn 40; !heap -s; ~*kn 24; q' 2>&1 | Select-Object -Last 400 }
exit 1
