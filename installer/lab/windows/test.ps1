# Tests a finished Windows installer with real installs, into stand-in FL Studios: fresh, update, removal, each choice, a file in use.
# For GitHub's machines only: it installs into Program Files and takes things away there again.
#
#   test.ps1 -Setup <the installer> -Files <the gathered folder it was made from> -Synth <folder with synth.ini>
#            [-FLHost <exe>] [-Vst3Host <exe>]    open the plugin whose path they are given, 0 = it works
#            [-OldZip <zip>] [-OldSetup <exe>]    the last published version, to update from: by hand and by its installer
#
# Exit code = failed checks.
param([Parameter(Mandatory)][string]$Setup, [Parameter(Mandatory)][string]$Files, [Parameter(Mandatory)][string]$Synth, [string]$FLHost, [string]$Vst3Host, [string]$OldZip, [string]$OldSetup)
$ErrorActionPreference = 'Stop'
if (!$env:GITHUB_ACTIONS) { throw 'Only for a GitHub machine: this installs and removes things in Program Files.' }
$Setup = (Resolve-Path $Setup).Path; $Files = (Resolve-Path $Files).Path.TrimEnd('\'); $Synth = (Resolve-Path $Synth).Path
$ini = @{}; Get-Content "$Synth\synth.ini" | Where-Object { $_ -match '^(\w+)=(.*)$' } | ForEach-Object { $ini[$Matches[1]] = $Matches[2] }
$Name = $ini.Name; $Midi = $ini.Midi; if (!$Name -or !$Midi -or !$ini.AppId) { throw 'synth.ini lacks Name, Midi or AppId' }
$ImageLine = "$env:ProgramFiles\Image-Line"; $App = "$env:ProgramFiles\$Name"; $Vst3 = "$env:CommonProgramFiles\VST3\$Name.vst3"
$Start = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\$Name"; $Desktop = "$env:PUBLIC\Desktop\$Name.lnk"; $Docs = [Environment]::GetFolderPath('MyDocuments')
$Uninstall = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall'; $Entry = "$Uninstall\{$($ini.AppId)}_is1"
$Work = Join-Path ([IO.Path]::GetTempPath()) 'installer-test'; $Log = "$Work\setup.log"; New-Item -ItemType Directory -Force $Work | Out-Null
$script:bad = 0; $Clock = [Diagnostics.Stopwatch]::StartNew()

function Check([bool]$good, [string]$what) { if ($good) { "PASS  $what" } else { "FAIL  $what"; $script:bad++ } }
function Say([string]$what) { "`n[{0,4:0} s] {1}" -f $Clock.Elapsed.TotalSeconds, $what }
function Run([string]$exe, [string]$options) { $p = Start-Process $exe $options -PassThru; $null = $p.Handle; if ($p.WaitForExit(180000)) { $p.ExitCode } else { $p.Kill($true); 'no answer in three minutes' } }
function Install([string]$options, [string]$exe = $Setup) { Run $exe "/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /LOG=`"$Log`" $options" }
function Remove([string]$from = $App) { $c = Run "$from\unins000.exe" '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART'; for ($i = 0; $i -lt 100 -and $c -eq 0 -and (Test-Path "$from\unins000.exe"); $i++) { Start-Sleep -Milliseconds 100 }; $c }
function Place([string]$file, [string]$text = 'not ours') { New-Item -ItemType Directory -Force (Split-Path $file) | Out-Null; [IO.File]::WriteAllText($file, $text) }
function StandIn([string]$dir) { Place "$dir\FL64.exe"; Place "$dir\Plugins\Fruity\Generators\Sytrus\Sytrus_x64.dll" } # as much of an FL Studio as the installer looks at
function Plugin([string]$dir) { "$dir\Plugins\Fruity\Generators\$Name" }
$script:hashes = @{}
function Hash([string]$file) { [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([IO.File]::ReadAllBytes($file))) }
function Built([string]$file) { if (!$script:hashes[$file]) { $script:hashes[$file] = Hash $file }; $script:hashes[$file] }

# Every file that must be in place after an install, and the built file it must equal
function Wanted([string[]]$studios, [bool]$withVst3 = $true, [bool]$withApp = $true) {
    $m = @{}
    foreach ($f in Get-ChildItem -LiteralPath $Files -Recurse -File) {
        $r = $f.FullName.Substring($Files.Length + 1)
        if ($r.StartsWith("FL Studio\$Name\")) { foreach ($d in $studios) { $m[(Plugin $d) + $r.Substring("FL Studio\$Name".Length)] = $f.FullName } }
        elseif ($r.StartsWith("VST3\$Name.vst3\")) { if ($withVst3) { $m["$env:CommonProgramFiles\$r"] = $f.FullName } }
        elseif ($r.StartsWith('Standalone\')) { if ($withApp) { $m["$App\$($f.Name)"] = $f.FullName } }
        elseif ($r -ne 'READ ME.txt') { $m["$App\$r"] = $f.FullName }
    }
    $m
}
function InPlace([string[]]$studios) { # what is in our places now, without the installer's own three files
    foreach ($d in @($App, $Vst3) + @($studios | ForEach-Object { Plugin $_ })) { if (Test-Path -LiteralPath $d) { Get-ChildItem -LiteralPath $d -Recurse -File -Force | ForEach-Object FullName } }
}
function Same([string]$what, $wanted, [string[]]$studios, [string[]]$foreign = @()) {
    $have = @(InPlace $studios | Where-Object { $_ -notin "$App\unins000.exe", "$App\unins000.dat", "$App\Installed files.txt" -and $_ -notin $foreign }); $set = [Collections.Generic.HashSet[string]]::new([string[]]$have)
    $missing = @($wanted.Keys | Where-Object { !$set.Contains($_) }); $extra = @($have | Where-Object { !$wanted.ContainsKey($_) }); $differ = @($wanted.Keys | Where-Object { $set.Contains($_) -and (Hash $_) -ne (Built $wanted[$_]) })
    Check ($wanted.Count -gt 0 -and !$missing -and !$extra -and !$differ) "${what}: $($wanted.Count) files in place, byte for byte as built"
    foreach ($k in 'missing', 'extra', 'differ') { $v = Get-Variable $k -ValueOnly; if ($v) { "      $k ($($v.Count)): $($v[0..2] -join ', ')" } }
}
function Mine { # everything of the user's that the synth keeps, and what it holds
    foreach ($d in "$Docs\$Name", "$Docs\$Name backups", "$env:APPDATA\$Name") { if (Test-Path $d) { Get-ChildItem $d -Recurse -File | ForEach-Object { "$($_.FullName) $(Hash $_.FullName)" } } }
    if (Test-Path "HKCU:\Software\$Name") { (Get-Item "HKCU:\Software\$Name").Property | ForEach-Object { "$_ $((Get-ItemProperty "HKCU:\Software\$Name").$_)" } }
}
function Gone([string]$what) { Check (!(Test-Path $App) -and !(Test-Path $Vst3) -and !(Test-Path $Start) -and !(Test-Path $Desktop) -and !(Test-Path $Entry)) "${what}: our folders, Start menu entries and the entry in Windows' list of programs are gone" }
function Clear-All { foreach ($d in $ImageLine, $App, $Vst3, $Start, "$Work\old", 'C:\Äänet ja Öljy', 'C:\Elsewhere') { if (Test-Path -LiteralPath $d) { Remove-Item -LiteralPath $d -Recurse -Force } }; Remove-Item "$Uninstall\FL Studio 21" -ErrorAction Ignore }

Clear-All; $a = "$ImageLine\FL Studio 2025"; $b = "$ImageLine\FL Studio 2026"; $c = "$ImageLine\FL Studio 2027"
foreach ($f in "$Docs\$Name\Presets\Mine.txt", "$Docs\$Name backups\Mine.txt", "$env:APPDATA\$Name\Mine.txt") { Place $f 'made by the user' }
New-Item "HKCU:\Software\$Name" -Force | Out-Null; Set-ItemProperty "HKCU:\Software\$Name" Mine 'made by the user'; $mine = (Mine) -join "`n"

Say 'A fresh install with two FL Studios'
StandIn $a; StandIn $b; Place "$ImageLine\Downloader\Downloader.exe"
Check ((Install) -eq 0) 'it says it is done'
Same 'both FL Studios, VST3, app and the rest' (Wanted $a, $b) ($a, $b)
Check ((Test-Path "$Start\$Name.lnk") -and (Test-Path "$Start\$Name guide.lnk") -and (Test-Path "$Start\$Midi.lnk") -and !(Test-Path $Desktop)) 'the app, the guide and the MIDI folder are in the Start menu, and nothing is on the desktop'
$e = Get-ItemProperty $Entry; Check ($e.DisplayName -eq $Name -and (Split-Path $Setup -Leaf) -eq "$Name-$($e.DisplayVersion)-Windows-Setup.exe") "Windows lists it as $($e.DisplayName) $($e.DisplayVersion)"
Check (((Mine) -join "`n") -eq $mine) "the user's own files and settings are as they were"
if ($FLHost) { & $FLHost "$(Plugin $b)\$((Get-ChildItem "$Files\FL Studio\$Name" -Filter *.dll)[0].Name)" | Out-Host; Check ($LASTEXITCODE -eq 0) 'the installed FL Studio plugin opens' }
if ($Vst3Host) { & $Vst3Host $Vst3 | Out-Host; Check ($LASTEXITCODE -eq 0) 'the installed VST3 opens' }
$mine = (Mine) -join "`n" # the hosts may have saved something, as a real one does

Say 'Updates'
Place "$App\$Midi\Renamed since.mid"; Add-Content "$App\Installed files.txt" "$Midi\Renamed since.mid"; $own = "$App\$Midi\My song.mid"; Place $own; Set-Content "$(Plugin $a)\$((Get-ChildItem (Plugin $a))[0].Name)" 'an older plugin'
Check ((Install) -eq 0) 'an update says it is done'
Same 'after it' (Wanted $a, $b) ($a, $b) $own
Check ((Test-Path $own) -and !(Test-Path "$App\$Midi\Renamed since.mid")) 'a MIDI file that is no longer part of it is gone, and one of the user''s in the same folder is left'

Say 'With another synth beside it'
$o = "$Work\other"; $of = "$o\files"; foreach ($f in 'FL Studio\Other Synth\Other_x64.dll', 'VST3\Other Synth.vst3\Contents\x86_64-win\Other Synth.vst3', 'Standalone\Other Synth.exe', 'Other MIDI\One.mid', 'Other Synth Users Guide.pdf', 'LICENSE') { Place "$of\$f" 'the other synth' }
Copy-Item "$Synth\*.png" $o; Copy-Item (Join-Path $Synth $ini.Icon) "$o\icon.ico"; Set-Content "$o\synth.ini" "[Synth]", 'Name=Other Synth', 'AppId=00000000-1111-2222-3333-444444444444', 'Midi=Other MIDI', 'Icon=icon.ico'
& "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" /Qp "/DSynth=$o" /DVersion=1.0 "/DFiles=$of" "/O$o" "$PSScriptRoot\setup.iss" | Out-Host
function Others { @("$env:ProgramFiles\Other Synth", "$env:CommonProgramFiles\VST3\Other Synth.vst3") + @($b | ForEach-Object { "$_\Plugins\Fruity\Generators\Other Synth" }) | Where-Object { Test-Path $_ } | ForEach-Object { Get-ChildItem $_ -Recurse -File } | ForEach-Object { "$($_.FullName) $(Hash $_.FullName)" } }
Check ((Install '' "$o\Other Synth-1.0-Windows-Setup.exe") -eq 0) 'the other synth installs'; $others = (Others) -join "`n"; Check (($others -split "`n").Count -ge 9) 'and is all there'

Say 'Removal, after one FL Studio has been deleted'
$foreign = "$(Plugin $b)\My notes.txt", "$Vst3\My notes.txt", $own; $foreign[0..1] | ForEach-Object { Place $_ }; Remove-Item $a -Recurse -Force
Check ((Remove) -eq 0) 'it says it is done'
$left = @(InPlace $a, $b); Check (($left.Count -eq 3) -and !($foreign | Where-Object { $_ -notin $left })) "nothing of ours is left, and the three files that are not ours are: $($left.Count)"
Check (!(Test-Path $Start) -and !(Test-Path $Entry) -and (Test-Path "$b\Plugins\Fruity\Generators\Sytrus\Sytrus_x64.dll")) 'the Start menu entries and the entry in Windows'' list are gone, and FL Studio''s own files are not'
Check (((Mine) -join "`n") -eq $mine) "the user's own files and settings are as they were"
Check (((Others) -join "`n") -eq $others -and (Test-Path "$Uninstall\{00000000-1111-2222-3333-444444444444}_is1")) 'the other synth is untouched'
Remove-Item -LiteralPath $foreign; Remove-Item $App, $Vst3 -Recurse; $null = Install; Check ((Remove "$env:ProgramFiles\Other Synth") -eq 0) 'the other synth goes'; Same 'and this one stays' (Wanted $b) $b; Check ((Remove) -eq 0) 'then this one goes too'; Gone 'after it'; Check (!(Test-Path (Plugin $b))) 'and so is the folder in FL Studio'

Say 'No FL Studio'
Clear-All; Check ((Install) -eq 0) 'it says it is done'; Same 'all but the FL Studio plugin' (Wanted @()) @(); $null = Remove; Gone 'removed'

Say 'Each choice left out'
StandIn $b
foreach ($t in @(@('vst3,app', @(), $true, $true), @('fl,app', @($b), $false, $true), @('fl,vst3', @($b), $true, $false))) {
    Check ((Install "/COMPONENTS=`"$($t[0])`" /TASKS=`"desktopicon`"") -eq 0) "only $($t[0])"; Same 'just that' (Wanted $t[1] $t[2] $t[3]) $b; Check ((Test-Path $Desktop) -eq $t[3] -and (Test-Path "$Start\$Name.lnk") -eq $t[3]) "with $(if ($t[3]) { 'the shortcut asked for' } else { 'no shortcut to an app that is not there' })"; $null = Remove; Gone 'removed' }

Say 'It remembers the choices'
StandIn $a; $null = Install "/FL=`"$b`" /COMPONENTS=`"fl,app`""; Same 'one FL Studio of two, no VST3' (Wanted $b $false) ($a, $b); $null = Install; Same 'the same again without being told' (Wanted $b $false) ($a, $b)
StandIn $c; $null = Install; Same 'and a new FL Studio gets the plugin' (Wanted ($b, $c) $false) ($a, $b, $c); $null = Remove; Gone 'removed'; Check (!(InPlace $a, $b, $c)) 'from every FL Studio'

Say 'FL Studio in other places'
Clear-All; $far = 'C:\Äänet ja Öljy\FL Studio 2026'; StandIn $far; StandIn $b
Check ((Install '/FL="C:\Windows"') -eq 7) 'a folder without FL Studio is refused'; Check ((Get-Content $Log -Raw) -match 'There is no FL Studio in C:\\Windows' -and !(Test-Path $App) -and !(InPlace $b)) 'the log says why, and nothing was installed'
Check ((Install "/FL=`"$far`"") -eq 0) 'a folder with spaces, Ä and Ö is taken'; Same 'just there' (Wanted $far) ($far, $b); $null = Install; Same 'and again in an update' (Wanted $far) ($far, $b); $null = Remove; Gone 'removed'; Check (!(InPlace $far, $b)) 'also from there'
$d = 'C:\Elsewhere\FL Studio 21'; StandIn $d; New-Item "$Uninstall\FL Studio 21" -Force | Out-Null; Set-ItemProperty "$Uninstall\FL Studio 21" UninstallString "`"$d\uninstall.exe`""; $null = Install; Same 'one that only Windows'' list of programs knows of is found' (Wanted $b, $d) ($b, $d, $far); $null = Remove

Say 'A plugin that is in use'
Clear-All; StandIn $b; $null = Install; $dll = (Get-ChildItem (Plugin $b))[0].FullName
$state = { (InPlace $b | ForEach-Object { "$_ $((Get-Item -LiteralPath $_).LastWriteTimeUtc.Ticks) $(Hash $_)" }) -join "`n" }; $before = & $state
$user = Start-Process powershell "-NoProfile -Command `"Add-Type -Name N -Namespace N -MemberDefinition '[DllImport(\`"kernel32\`", CharSet = CharSet.Unicode)] public static extern IntPtr LoadLibrary(string f);'; if ([N.N]::LoadLibrary('$dll') -ne 0) { Set-Content '$Work\loaded' yes }; Start-Sleep 90`"" -PassThru -WindowStyle Hidden; for ($i = 0; $i -lt 100 -and !(Test-Path "$Work\loaded"); $i++) { Start-Sleep -Milliseconds 200 }
Check (Test-Path "$Work\loaded") 'another program has loaded it'
Check ((Install) -eq 7) 'the installer stops with its own exit code'; $said = [regex]::Match((Get-Content $Log -Raw), '\S+ \S+ +(.* is using .*)').Groups[1].Value; Check ($said -match 'PowerShell.* is using') "and says who: $said"
Check ((& $state) -eq $before) 'nothing was changed'
Check ((Remove) -ne 0) 'the uninstaller stops too'; Check ((& $state) -eq $before -and (Test-Path $Entry)) 'nothing was removed'
Check (!$user.HasExited) 'and the program still runs'; $user.Kill(); $user.WaitForExit(); Remove-Item "$Work\loaded"
$held = [IO.File]::Open("$App\$Name Users Guide.pdf", 'Open', 'Read', 'Read'); Check ((Install) -eq 7 -and (& $state) -eq $before) 'the same with the guide open in a reader that holds on to it'; $held.Dispose()
Check ((Install) -eq 0) 'with both closed it installs'; $null = Remove; Gone 'removed'

if ($OldZip) {
    Say "Over $(Split-Path $OldZip -Leaf), copied in by hand"
    Clear-All; StandIn $a; StandIn $b; Expand-Archive $OldZip "$Work\old"; $a, $b | ForEach-Object { Copy-Item "$Work\old\FL Studio\$Name" "$_\Plugins\Fruity\Generators" -Recurse }; New-Item -ItemType Directory -Force (Split-Path $Vst3), $App | Out-Null; Copy-Item "$Work\old\VST3\$Name.vst3" (Split-Path $Vst3) -Recurse; Copy-Item "$Work\old\Standalone" $App -Recurse
    Check ((Install) -eq 0) 'it says it is done'; Same 'the new files and none of the old' (Wanted $a, $b) ($a, $b); $null = Remove; Gone 'removed'; Check (!(Test-Path (Plugin $a)) -and !(Test-Path (Plugin $b))) 'with the folders that were made by hand'
    Copy-Item (Get-ChildItem "$Work\old\VST3" -Recurse -File -Filter *.vst3)[0].FullName $Vst3; Check ((Install) -eq 0) 'over the VST3''s inner file, copied alone'; Same 'a proper VST3 folder now' (Wanted $a, $b) ($a, $b); $null = Remove; Gone 'removed'
}
if ($OldSetup) {
    Say "Over $(Split-Path $OldSetup -Leaf)"
    Clear-All; StandIn $a; StandIn $b; Check ((Install "/FL=`"$b`" /COMPONENTS=`"fl,vst3`"" (Resolve-Path $OldSetup).Path) -eq 0) 'the last version installs'; Check ((Install) -eq 0) 'and this one over it'; Same 'with the choices made then' (Wanted $b $true $false) ($a, $b); $null = Remove; Gone 'removed'
}
Check (((Mine) -join "`n") -eq $mine) "after all of it the user's own files and settings are as they were"
Clear-All; Say "$($script:bad) failed"; exit $script:bad
