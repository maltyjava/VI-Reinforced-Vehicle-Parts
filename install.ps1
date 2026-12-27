# VI - Reinforced Vehicle Parts: installer
# Puts the mod's plugin, crumple.asi, in your launcher's mods folder, and a second copy in the plugins folder beside the
# launcher's program, where VISE looks. That is the whole mod: no game file is read, changed or copied. The plugin needs VISE
# or ViceHook. With neither, this offers to download ViceHook: only from its author's GitHub release, and only the exact file
# listed below (checked by SHA-256). Files of older versions of this mod (up to 0.11.4) are taken out.
param(
  [string]$Mods,       # your launcher's mods folder
  [switch]$Uninstall,
  [switch]$Yes,        # answer yes to the scan and the download
  [switch]$Force,      # skip the checks for VISE and for a crumple.asi of another mod
  [string]$SearchRoot, # look for launchers here instead of on every drive ("D:\Games;E:\")
  [int]$Depth = 6      # how many folders deep to look
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Name = 'vi-reinforced-vehicle-parts'
$Version = '0.12.4'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path

$HookVersion = '0.34.0'  # the ViceHook that is downloaded if there is none
$HookMinimum = '0.29.2'  # the oldest ViceHook this mod is tested with
$ViseVersion = '0.9.9'   # the oldest VISE this mod can use; before that, VISE and ViceHook can also crash the game together
$HookZip = @{ Url = 'https://github.com/0x000NULL/vicehook/releases/download/v0.34.0/ViceHook-0.34.0-windows-x64.zip'; Sha = '08189f38ab1953d3db2ff893494fdfcc9906bdcde581e91ddd4e817b85391940' }

# ---- small helpers -------------------------------------------------------------------------------------------------

function Stop-Here([string]$Text) { Write-Host ''; Write-Host "STOPPED: $Text" -ForegroundColor Red; exit 1 }
function Say([string]$Text) { Write-Host $Text }
function Get-Sha([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLower() }
function Test-Dir([string]$Path) { $Path -and (Test-Path -LiteralPath $Path -PathType Container) }
function Test-File([string]$Path) { $Path -and (Test-Path -LiteralPath $Path -PathType Leaf) }
function Get-Clean([string]$Path) { "$Path".Trim().Trim('"').TrimEnd('\', '/') }
function Confirm-It([string]$Question, [bool]$Default = $true) {
  if ($Yes -and $Default) { Say "$Question yes"; return $true }
  $answer = Read-Host "$Question $(if ($Default) { '[Y/n]' } else { '[y/N]' })"
  if ("$answer" -match '^\s*(y|yes|j|ja|o|oui)\s*$') { return $true }
  if ("$answer".Trim() -eq '') { return $Default }
  $false
}
# one of a list by its number; Enter stops, and 0 means "none of these" (nothing is returned)
function Select-One([string]$Title, [object[]]$Items, [scriptblock]$Line) {
  Say ''; Say $Title
  for ($i = 0; $i -lt $Items.Count; $i++) { Say ("  {0}. {1}" -f ($i + 1), (& $Line $Items[$i])) }
  Say '  0. Another one: I will type its folder'
  while ($true) {
    $answer = "$(Read-Host 'Number (Enter stops)')".Trim()
    if ($answer -eq '') { Stop-Here 'nothing was chosen. Nothing was changed.' }
    if ($answer -eq '0') { return $null }
    $n = 0; if ([int]::TryParse($answer, [ref]$n) -and $n -ge 1 -and $n -le $Items.Count) { return $Items[$n - 1] }
    Say "Type a number from 0 to $($Items.Count)."
  }
}
function Get-Download($What, [string]$Path) {
  Say "Downloading $($What.Url)"
  try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    (New-Object Net.WebClient).DownloadFile($What.Url, $Path)
  } catch { Stop-Here "the download failed: $($_.Exception.GetBaseException().Message) Nothing was installed." }
  if ((Get-Sha $Path) -ne $What.Sha) { Stop-Here 'the downloaded file is not the expected one (its SHA-256 differs), so it was not used. Nothing was installed.' }
}

# ---- finding the launchers ---------------------------------------------------------------------------------------------

# the folder VISE is in, if it is in one of these
function Find-Vise([string[]]$Dirs) { $Dirs | Where-Object { Test-File "$_\vise_core.dll" } | Select-Object -First 1 }

# VISE's version, or nothing when it can't be told. Windows may not show the version in VISE's files, although it is
# written in them, so this looks for it there, and then in the file VISE's installer leaves.
function Get-ViseVersion([string]$Dir) {
  $text = [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes("$Dir\vise_core.dll"))
  $m = [regex]::Match($text, 'FileVersion\x00+(\d{1,5})\.(\d{1,5})\.(\d{1,5})')
  if (-not $m.Success -and (Test-File "$Dir\vise-bundle.json")) {
    $m = [regex]::Match([IO.File]::ReadAllText("$Dir\vise-bundle.json"), '"version"\s*:\s*"(\d{1,5})\.(\d{1,5})\.(\d{1,5})')
  }
  if ($m.Success) { New-Object Version ([int]$m.Groups[1].Value), ([int]$m.Groups[2].Value), ([int]$m.Groups[3].Value) }
}

# is this ViceHook.dll the one that comes with VISE?
function Test-ViseHook([string]$Path) { (Test-File $Path) -and [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($Path)).Contains('vise_compat_vicehook_') }

# The mods folder a launcher program uses: the first of its folders that already has ViceHook, else the first there is,
# else a new one beside the program. larp keeps its program in "bin" and looks beside that folder first.
function Get-Launcher([string]$ExePath) {
  $dir = Split-Path $ExePath; $top = if ((Split-Path $dir -Leaf) -eq 'bin') { Split-Path $dir } else { $dir }
  $vodka = (Split-Path $ExePath -Leaf) -eq 'vodka.exe'
  $label = if ($vodka) { 'VODKA' } elseif ((Test-File "$top\lmb.toml") -or (Test-File "$dir\lmb.toml")) { 'LMB (larp-more-better)' } else { 'larp' }
  $list = @(@("$top\mods", "$dir\mods") | Select-Object -Unique | Where-Object { Test-Dir $_ })
  if ($vodka) { if (Test-Dir $script:VodkaExtra) { $list += $script:VodkaExtra } } elseif (Test-Dir "$env:LOCALAPPDATA\larp") { $list += "$env:LOCALAPPDATA\larp\mods" }
  if (Test-Dir $env:LARP_MODS_DIR) { $list += $env:LARP_MODS_DIR }
  $mods = @($list | Where-Object { Test-File "$_\ViceHook.dll" }) + $list + "$top\mods" | Select-Object -First 1
  New-Object PSObject -Property @{ Label = $label; Folder = $top; Mods = Get-Clean $mods; Program = $dir; Vise = Find-Vise $dir, $top }
}
function Find-Launchers {
  $launchers = @(); $script:VodkaExtra = $null
  # what VODKA's launcher remembers
  $config = "$env:APPDATA\app.skuza.vodka\launcher-config.json"
  if (Test-File $config) {
    try {
      $paths = ([IO.File]::ReadAllText($config) | ConvertFrom-Json).paths
      if ($paths.modsDir) { $script:VodkaExtra = Get-Clean $paths.modsDir }
    } catch { }
  }
  # launchers that keep their mods in the user's own folders
  foreach ($known in @(@('VIctory', $env:VICTORY_HOME, "$env:LOCALAPPDATA\victory"), @('darner', $env:DARNER_HOME, "$env:LOCALAPPDATA\darner"))) {
    $home1 = if (Test-Dir $known[1]) { $known[1] } else { $known[2] }
    if (Test-Dir $home1) { $launchers += New-Object PSObject -Property @{ Label = $known[0]; Folder = $home1; Mods = "$home1\mods"; Vise = Find-Vise $home1 } }
  }
  if (Test-File "$env:LOCALAPPDATA\VODKA\vodka.exe") { $launchers += Get-Launcher "$env:LOCALAPPDATA\VODKA\vodka.exe" }
  # every fixed drive, a few folders deep, without system folders and links
  $roots = if ($SearchRoot) { @($SearchRoot -split ';' | Where-Object { $_ }) } else {
    @([IO.DriveInfo]::GetDrives() | Where-Object { $_.DriveType -eq 'Fixed' -and $_.IsReady } | ForEach-Object { $_.RootDirectory.FullName }) + @($env:USERPROFILE) }
  Say "Looking in $($roots -join ', ') (this can take a minute)..."
  $skip = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
  foreach ($s in 'Windows', 'Windows.old', '$Recycle.Bin', 'System Volume Information', 'ProgramData', 'AppData', 'WindowsApps', 'node_modules', '.git') { [void]$skip.Add($s) }
  $seen = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
  $queue = New-Object 'System.Collections.Generic.Queue[object]'
  foreach ($r in $roots) { if (Test-Dir $r) { $queue.Enqueue(@([IO.Path]::GetFullPath($r), 0)) } }
  while ($queue.Count) {
    $dir, $level = $queue.Dequeue()
    if (-not $seen.Add($dir.TrimEnd('\'))) { continue }
    if ([IO.File]::Exists("$dir\game_scarlett_master.exe")) { continue }  # the game's own folder
    foreach ($exe in 'larp.exe', 'vodka.exe') { if ([IO.File]::Exists("$dir\$exe")) { $launchers += Get-Launcher "$dir\$exe" } }
    if ($level -ge $Depth) { continue }
    try {
      foreach ($sub in (New-Object IO.DirectoryInfo $dir).EnumerateDirectories()) {
        if ($skip.Contains($sub.Name) -or ($sub.Attributes -band [IO.FileAttributes]::ReparsePoint)) { continue }
        $queue.Enqueue(@($sub.FullName, ($level + 1)))
      }
    } catch { }  # a folder this user can't read
  }
  $byMods = [ordered]@{}; foreach ($l in $launchers) { if (-not $byMods.Contains($l.Mods.ToLower())) { $byMods[$l.Mods.ToLower()] = $l } }
  @($byMods.Values)
}
function Get-State($Launcher) {
  if (Test-File "$($Launcher.Mods)\$Name.txt") { 'this mod is installed' } elseif ($Launcher.Vise) { 'has VISE' } elseif (Test-File "$($Launcher.Mods)\ViceHook.dll") { 'has ViceHook' } else { 'no ViceHook yet' }
}

# is this crumple.asi one of ours? All versions have one of these texts in them
function Test-Ours([string]$Path) { [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($Path)) -match 'vi-reinforced-parts|crumple: ready' }

# Where VISE looks for plugins, or would if it is installed later: the plugins folder beside VISE, else beside the launcher's
# program (VISE's installer puts VISE there). Nothing when that program can't be found.
function Get-PluginsDir {
  if ($ViseDir) { return "$ViseDir\plugins" }
  if ($Launcher -and $Launcher.Program) { return "$($Launcher.Program)\plugins" }
  foreach ($dir in "$parent\bin", $parent) { if ((Test-Dir $dir) -and (Get-ChildItem -LiteralPath $dir -Filter '*.exe' -File | Select-Object -First 1)) { return "$dir\plugins" } }
}
# every copy of the plugin outside the mods folder: in plugins, and where VISE's installer puts mods aside
function Find-Copies {
  $places = @(Get-PluginsDir) + @($parent, "$parent\bin" | ForEach-Object { "$_\plugins" })
  if (Test-File $Record) { $places += @([IO.File]::ReadAllLines($Record) | Where-Object { $_ -like 'Second copy: *' } | ForEach-Object { Split-Path $_.Substring(13) }) }
  $places += @($places | Where-Object { $_ } | ForEach-Object { "$(Split-Path $_)\mods_disabled_external" })
  $places | Where-Object { Test-Dir $_ } | ForEach-Object { [IO.Path]::GetFullPath($_).TrimEnd('\') } | Select-Object -Unique |
    ForEach-Object { Get-ChildItem -LiteralPath $_ -Filter 'crumple*.asi' -File } | Where-Object { Test-Ours $_.FullName } | ForEach-Object { $_.FullName }
}

function Remove-IfEmpty([string]$Dir) { if ((Test-Dir $Dir) -and -not (Get-ChildItem -LiteralPath $Dir -Force | Select-Object -First 1)) { Remove-Item -LiteralPath $Dir -Force } }

# Up to 0.11.4 the mod was made of changed copies of game files: shop lists, and a rebuilt packs.rpf of about 5 GB. The plugin
# doesn't need them. Takes out only what that installer made, and leaves packs.rpf alone when another mod is in it too.
function Remove-OldFiles {
  foreach ($old in "$Mods\loose\$Name", "$Mods\scripts\durability-upgrades") {
    if (-not (Test-Dir $old)) { continue }
    Remove-Item -LiteralPath $old -Recurse -Force; Say "Removed $old"
    Remove-IfEmpty (Split-Path $old)
  }
  $list = "$Mods\vicerpf\mods.json"
  if (-not (Test-File $list)) { return }
  $state = $null; try { $state = [IO.File]::ReadAllText($list) | ConvertFrom-Json } catch { }
  $names = @($state.mods | ForEach-Object { $_.name })
  if ($names -notcontains $Name) { return }
  $others = @($names | Where-Object { $_ -ne $Name }) + @($state.entries | Where-Object { $_ }) + @($state.undo | Where-Object { $_ }) + @($state.deployed | Where-Object { $_ -and $_ -ne 'packs.rpf' }) + @($state.live | Where-Object { $_ })
  if ($others.Count) {
    Say "Left $Mods\rpf\packs.rpf where it is: another mod uses it too. The vehicle parts of the old version in it do no harm."
    return
  }
  $packs = "$Mods\rpf\packs.rpf"
  if (Test-File $packs) { $size = (Get-Item -LiteralPath $packs).Length; Remove-Item -LiteralPath $packs -Force; Say ("Removed {0} ({1:0.0} GB)" -f $packs, ($size / 1GB)) }
  Remove-IfEmpty "$Mods\rpf"
  if (Test-Dir "$Mods\vicerpf\packages\$Name") { Remove-Item -LiteralPath "$Mods\vicerpf\packages\$Name" -Recurse -Force }
  foreach ($file in $list, "$Mods\vicerpf\lock") { if (Test-File $file) { Remove-Item -LiteralPath $file -Force } }
  Remove-IfEmpty "$Mods\vicerpf\packages"; Remove-IfEmpty "$Mods\vicerpf"
  if (Test-File "$Mods\vicerpf_mods.dll") { Say 'The mod loader (vicerpf_mods.dll) is still there. This mod does not need it any more, but other mods may.' }
}

# ---- what to do ----------------------------------------------------------------------------------------------------

Say "VI - Reinforced Vehicle Parts $Version"
if (Get-Process -Name larp, larp-znver5, vodka, victory, darner, game_scarlett_master -ErrorAction SilentlyContinue) { Stop-Here 'the game is still running, or your launcher has it open in the background. Close both, wait a few seconds and try again.' }
if (-not $Uninstall -and -not (Test-File "$Here\crumple.asi")) { Stop-Here 'crumple.asi is not next to this installer. Unpack the whole zip first. A virus scanner may also have removed it.' }
$Launcher = $null
if (-not $Mods) {
  if (Confirm-It 'Scan this PC for your launchers?') {
    $list = @(Find-Launchers); if ($Uninstall) { $list = @($list | Where-Object { Test-File "$($_.Mods)\$Name.txt" }) }
    if ($list.Count -eq 1) { $Launcher = $list[0]; Say "Launcher found: $($Launcher.Label), mods folder $($Launcher.Mods) ($(Get-State $Launcher))" }
    elseif ($list.Count) {
      $title = if ($Uninstall) { 'Remove the mod from which launcher?' } else { 'Install the mod to which launcher?' }
      $Launcher = Select-One $title $list { param($l) "$($l.Label): $($l.Mods) ($(Get-State $l))" }
    } else { Say $(if ($Uninstall) { 'No launcher has this mod.' } else { 'No launcher was found.' }) }
    if ($Launcher) { $Mods = $Launcher.Mods }
  }
}
if (-not $Mods) { $Mods = Read-Host "Your launcher's folder, or its mods folder" }
$Mods = Get-Clean $Mods
if (-not $Mods) { Stop-Here 'no folder was given. Nothing was changed.' }
if (Test-File "$Mods\game_scarlett_master.exe") { Stop-Here "$Mods is the game folder. The mods folder belongs to your launcher." }
foreach ($exe in 'vodka.exe', 'larp.exe', 'bin\larp.exe') { if (-not $Launcher -and (Test-File "$Mods\$exe")) { $Launcher = Get-Launcher "$Mods\$exe"; $Mods = $Launcher.Mods; Say "That is the launcher's own folder. Its mods folder is $Mods" } }
$parent = Split-Path $Mods
if (-not $Launcher -and $parent) { foreach ($exe in 'vodka.exe', 'larp.exe', 'bin\larp.exe') { if (-not $Launcher -and (Test-File "$parent\$exe")) { $Launcher = Get-Launcher "$parent\$exe" } } }
if (-not (Test-Dir $Mods)) {
  if ($Uninstall -or -not (Test-Dir $parent)) { Stop-Here "there is no folder $Mods" }
  if (-not $Launcher -and -not (Confirm-It "There is no folder $Mods. Make it?")) { Stop-Here 'nothing was changed.' }
}
$Plugin = Join-Path $Mods 'crumple.asi'
$Record = Join-Path $Mods "$Name.txt"      # written by this installer: says that the files are ours
$ViseDir = if ($Launcher -and $Launcher.Vise) { $Launcher.Vise } else { Find-Vise "$parent\bin", $parent }
$PluginsDir = Get-PluginsDir

if ($Uninstall) {
  if (-not (Test-File $Record)) { Stop-Here "this installer has not put the mod in $Mods" }
  foreach ($path in @(Find-Copies) + $Plugin + $Record) { if (Test-File $path) { Remove-Item -LiteralPath $path -Force; Say "Removed $path"; if ((Split-Path (Split-Path $path) -Leaf) -eq 'plugins') { Remove-IfEmpty (Split-Path $path) } } }
  Remove-OldFiles
  Say ''; Say 'The mod is out. Your saves were not touched, and ViceHook and VISE are as they were.'
  exit 0
}
foreach ($path in @($Plugin) + @($PluginsDir | Where-Object { $_ } | ForEach-Object { "$_\crumple.asi" })) {
  if (-not $Force -and (Test-File $path) -and -not (Test-Ours $path)) { Stop-Here "$path is already there, and it is not from this mod. Nothing was changed." }
}

# ---- can it run here? ------------------------------------------------------------------------------------------------

$viseHook = $false  # does VISE bring the ViceHook.dll that the plugin needs?
if ($ViseDir) {
  $have = Get-ViseVersion $ViseDir
  if (-not $Force -and $have -and $have -lt [version]$ViseVersion) { Stop-Here "VISE $have is in $ViseDir. This mod needs VISE $ViseVersion or newer. Update VISE first. Nothing was changed." }
  $viseHook = Test-ViseHook "$ViseDir\ViceHook.dll"
  Say ''; Say "$(if ($have) { "VISE $have" } else { 'VISE' }) is in this launcher too. The mod works with it."
  if (-not $have) { Say "Its version could not be read. If it is older than $ViseVersion, update it." }
}
if ($Launcher -and ((Test-File "$($Launcher.Folder)\larp_hal.dll") -or (Test-File "$($Launcher.Folder)\bin\larp_hal.dll"))) {
  Say ''; Say 'This LMB is version 0.9 or newer. An earlier version of this mod was tested with LMB 0.9.0.'
}
$hasHook = Test-File "$Mods\ViceHook.dll"
$needHook = -not $hasHook -and -not $viseHook
if ($hasHook -and (Test-ViseHook "$Mods\ViceHook.dll")) {
  if (-not $ViseDir -and -not $Force) { Stop-Here "The ViceHook.dll in $Mods belongs to VISE, but VISE itself is not here. Install VISE again, or delete that file and run this again to get the real ViceHook. Nothing was changed." }
} elseif ($hasHook) {
  $info = (Get-Item -LiteralPath "$Mods\ViceHook.dll").VersionInfo; $have = $null
  if (-not ($info.ProductName -eq 'ViceHook' -and [version]::TryParse("$($info.FileVersion)", [ref]$have) -and $have -ge [version]$HookMinimum)) {
    Say ''; Say "The ViceHook.dll in $Mods is $(if ($have) { "version $have" } else { 'not an official build' }). This mod is made for ViceHook $HookMinimum or newer: https://github.com/0x000NULL/vicehook/releases"
    if (-not (Confirm-It 'Go on anyway?' $false)) { Stop-Here 'update ViceHook first. Nothing was changed.' }
  }
}

# ---- install -----------------------------------------------------------------------------------------------------------

$Work = Join-Path ([IO.Path]::GetTempPath()) ("$Name-" + [Guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Path $Work | Out-Null
try {
  if ($needHook) {
    Say ''; Say "ViceHook is not installed in $Mods. This mod needs it (or VISE) to run."
    if (-not (Confirm-It "Download ViceHook $HookVersion from GitHub (github.com/0x000NULL, 18 MB) and install it?")) { Stop-Here 'nothing was changed. README.md says how to install ViceHook by hand.' }
    Get-Download $HookZip "$Work\hook.zip"
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [IO.Compression.ZipFile]::OpenRead("$Work\hook.zip")
    try {
      $entry = $zip.Entries | Where-Object { $_.FullName.Replace('\', '/') -eq 'bin/ViceHook.dll' } | Select-Object -First 1
      if (-not $entry) { Stop-Here "ViceHook.dll is not in ViceHook's download. Nothing was installed." }
      [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, "$Work\ViceHook.dll", $true)
    } finally { $zip.Dispose() }
  }
  Say ''
  New-Item -ItemType Directory -Force -Path $Mods | Out-Null
  if ($needHook) { Copy-Item -LiteralPath "$Work\ViceHook.dll" -Destination $Mods; Say "Added ViceHook.dll to $Mods" }
  foreach ($dir in @($Mods) + @($PluginsDir | Where-Object { $_ })) {
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    Copy-Item -LiteralPath "$Here\crumple.asi" -Destination $dir -Force; Say "Added crumple.asi to $dir"
    if ((Get-Sha "$dir\crumple.asi") -ne (Get-Sha "$Here\crumple.asi")) { Stop-Here 'crumple.asi was not copied right. A virus scanner may have stopped it.' }
  }
  Set-Content -LiteralPath $Record -Encoding UTF8 -Value (@("VI - Reinforced Vehicle Parts $Version, put here by its installer. Uninstall with: uninstall.bat") + @($PluginsDir | Where-Object { $_ } | ForEach-Object { "Second copy: $_\crumple.asi" }))
  Remove-OldFiles
} finally { Remove-Item -LiteralPath $Work -Recurse -Force -ErrorAction SilentlyContinue }
Say ''
Say 'Installed. In the game: any mod shop > Bodywork > Durability.'
if (-not $PluginsDir) { Say "The launcher's program was not found, so VISE's copy was left out. If you install VISE later, run this installer again." }
elseif ($ViseDir -and -not $hasHook -and -not $needHook) { Say 'The mod runs on VISE here. If you take VISE out later, run this installer again: it then needs ViceHook.' }
elseif (-not $ViseDir) { Say 'You can install VISE later too: its copy of the mod is already in place.' }
Say "If the tab is missing, a message in the game says so, and $(if ($ViseDir) { "vise.log in $ViseDir or " })ViceHook.log in the mods folder says more (lines with ""durability"")."
