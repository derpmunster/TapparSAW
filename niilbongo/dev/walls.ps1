# NiilBongo's tests on a real Windows with a wall behind every piece of memory (Windows' full page heap): a use beyond its end or after it was given back stops at that very line,
# also inside Windows' own parts, which no test here can see into. For GitHub's machines (build.yml, the look "walls"): pwsh niilbongo/dev/walls.ps1 <build folder>, after a build with
# names (CL=/Z7, LINK=/DEBUG). Of each crash Microsoft's debugger tells where every thread was. The way to catch them is TapparSAW's (its dev/pluginval.ps1).
param([string]$Build = 'build')
foreach ($e in 'NBFakeHost.exe', 'NBVst3Host.exe', 'NBWinPanelTest.exe', 'NBOpenTest.exe', 'pluginval.exe') {
    $k = "HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\$e"; New-Item $k -Force | Out-Null
    Set-ItemProperty $k GlobalFlag 0x02000000 -Type DWord; Set-ItemProperty $k PageHeapFlags 3 -Type DWord }
$dumps = "$pwd\dumps"; $wer = 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting'; New-Item $dumps -ItemType Directory -Force | Out-Null; New-Item "$wer\LocalDumps" -Force | Out-Null # Windows keeps the memory of a program that crashes
Set-ItemProperty $wer Disabled 0 -Type DWord; Set-ItemProperty "$wer\LocalDumps" DumpFolder $dumps; Set-ItemProperty "$wer\LocalDumps" DumpType 2 -Type DWord; Set-ItemProperty "$wer\LocalDumps" DumpCount 20 -Type DWord
$cdb = "${env:ProgramFiles(x86)}\Windows Kits\10\Debuggers\x64\cdb.exe"
& powershell.exe -NoProfile -Command "[Environment]::FailFast('on purpose')" *> $null; for ($i = 0; $i -lt 20 -and !(Get-ChildItem $dumps); ++$i) { Start-Sleep 1 } # does the net hold?
"a crash on purpose: $(@(Get-ChildItem $dumps).Count) picture of its memory, debugger $(if (Test-Path $cdb) { 'there' } else { 'missing' })"; Get-ChildItem $dumps | Remove-Item
ctest --test-dir $Build -C Release -R 'niilbongo_(opens|fl_plugin|vst3|window)' --verbose --timeout 900 2>&1 | Select-String '^\d+: (FAIL|--|      )|failed|Passed|Failed|\*\*\*|tests passed'
bash niilbongo/dev/pluginval.sh Windows "$Build/out-niilbongo/VST3/NiilBongo.vst3"
Start-Sleep 5; $all = @(Get-ChildItem $dumps -Filter *.dmp); "$($all.Count) crashes"
if (Test-Path $cdb) { foreach ($d in $all | Select-Object -First 4) { "=== $($d.Name)"; & $cdb -z $d.FullName -y 'srv*C:\symbols*https://msdl.microsoft.com/download/symbols' -lines -c '.ecxr; kn 40; ~*kn 24; q' 2>&1 | Select-Object -Last 300 } }
exit 0
