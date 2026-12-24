# The VST3 in pluginval many times on a real Windows, for a crash that comes once in many runs: pwsh dev/pluginval.ps1 <TapparSAW.vst3> <rounds> [first seed] [how many at once], after bash dev/pluginval.sh Windows <TapparSAW.vst3> fetch.
# Microsoft's debugger watches each run and says where every thread was when it crashes, with our names and lines if the VST3 was built with -DNAMES=ON. build.yml's looks "pluginval 48" and "walls pluginval 24 100 2".
param([Parameter(Mandatory)][string]$Plugin, [int]$Rounds = 24, [int]$First = 1, [int]$AtOnce = 4)
$plug = (Resolve-Path $Plugin).Path; Set-Location pluginval; $here = $pwd.Path; $env:_NO_DEBUG_HEAP = 1 # a watched program gets a slower heap otherwise
$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe"; if (!(Test-Path $cdb)) { "no debugger here: $cdb"; exit 2 }
'.echo CRASHED', '.lastevent', 'r', 'kn 40', '~*kn 24', 'q' | Set-Content crash.txt
$watch = '-g -G -lines -y "srv*C:\symbols*https://msdl.microsoft.com/download/symbols" -c "$$><{0}\crash.txt" ' -f $here
$t = Start-Process $cdb ($watch + 'rundll32.exe kernel32.dll,DebugBreak') -PassThru -NoNewWindow -RedirectStandardOutput try.txt; $null = $t.WaitForExit(90000)
if (!(Select-String -Quiet '^CRASHED' try.txt)) { 'the debugger did not see a crash made on purpose:'; Get-Content try.txt -Tail 30; exit 2 }
$start = Get-Date
$runs = $First..($First + $Rounds - 1) | ForEach-Object -ThrottleLimit $AtOnce -Parallel {
    $s = Get-Date; $log = "$using:here\log$_.txt"
    $p = Start-Process $using:cdb "$using:watch `"$using:here\pluginval.exe`" --strictness-level 10 --random-seed $_ --timeout-ms 120000 --verbose --validate `"$using:plug`"" -PassThru -NoNewWindow -RedirectStandardOutput $log
    $p.WaitForExit()
    [pscustomobject]@{ seed = $_; log = $log; good = (Select-String -Quiet '^SUCCESS' $log) -and !(Select-String -Quiet '^CRASHED|\*\*\* FAILED' $log); groups = @(Select-String '^Completed tests in' $log).Count; seconds = [int]((Get-Date) - $s).TotalSeconds }
}
$bad = @($runs | Where-Object good -eq $false); "$Rounds runs of pluginval, $AtOnce at once, in $([int]((Get-Date) - $start).TotalSeconds) s, $($runs[0].groups) groups of tests each, $($bad.Count) ended badly"
foreach ($r in $bad | Select-Object -First 5) { "=== seed $($r.seed): ended after $($r.groups) groups and $($r.seconds) s"; $at = (Select-String '^CRASHED' $r.log | Select-Object -First 1).LineNumber; if ($at) { Get-Content $r.log | Select-Object -Skip ($at - 12) -First 400 } else { Get-Content $r.log -Tail 40 } }
exit [int]($bad.Count -gt 0)
