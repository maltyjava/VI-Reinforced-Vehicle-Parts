# VI - Reinforced Vehicle Parts: installer
# Puts the mod's plugin, crumple.asi, in your launcher's mods folder. That is the whole mod: no game file is read, changed or
# copied. The plugin needs ViceHook. If that is missing, this offers to download it: only from its author's GitHub release,
# and only the exact file listed below (checked by SHA-256). Files of older versions of this mod (up to 0.11.4) are taken out.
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
$Version = '0.12.3'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path

$HookVersion = '0.34.0'  # the ViceHook that is downloaded if there is none
$HookMinimum = '0.29.2'  # the oldest ViceHook this mod is tested with
$ViseVersion = '0.9.9'   # the first VISE that is made to run next to the real ViceHook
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
  New-Object PSObject -Property @{ Label = $label; Folder = $top; Mods = Get-Clean $mods; Vise = Find-Vise $dir, $top }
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
  if (Test-File "$($Launcher.Mods)\$Name.txt") { 'this mod is installed' } elseif (Test-File "$($Launcher.Mods)\ViceHook.dll") { 'has ViceHook' } else { 'no ViceHook yet' }
}

# is this crumple.asi one of ours? All versions have one of these texts in them
function Test-Ours([string]$Path) { [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($Path)) -match 'vi-reinforced-parts|crumple: ready' }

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

if ($Uninstall) {
  if (-not (Test-File $Record)) { Stop-Here "this installer has not put the mod in $Mods" }
  foreach ($path in $Plugin, $Record) { if (Test-File $path) { Remove-Item -LiteralPath $path -Force; Say "Removed $path" } }
  Remove-OldFiles
  Say ''; Say 'The mod is out. Your saves were not touched, and ViceHook is still there.'
  exit 0
}
if (-not $Force -and (Test-File $Plugin) -and -not (Test-Ours $Plugin)) { Stop-Here "$Plugin is already there, and it is not from this mod. Nothing was changed." }

# ---- can it run here? ------------------------------------------------------------------------------------------------

$viseDir = if ($Launcher -and $Launcher.Vise) { $Launcher.Vise } else { Find-Vise $parent }
if ($viseDir -and -not $Force) {
  $have = Get-ViseVersion $viseDir
  if ($have -and $have -lt [version]$ViseVersion) {
    Stop-Here "VISE $have is in $viseDir. This mod needs ViceHook, and before VISE $ViseVersion the two can crash the game together. Update VISE first. Nothing was changed."
  }
  Say ''
  if ($have) { Say "VISE $have is in this launcher too." }
  else { Say "VISE is in this launcher too, and its version could not be read. If it is older than $ViseVersion, update it first: before that, VISE and ViceHook can crash the game together." }
  Say "Since $ViseVersion VISE is made to run next to ViceHook, but this mod has not been tested in the game with both yet."
  Say "  - Later, VISE's installer may offer to move your mods to plugins\ and put ViceHook aside. Answer No: this mod needs the real ViceHook."
  if ([IO.Path]::GetFullPath("$viseDir\mods") -ne [IO.Path]::GetFullPath($Mods)) { Say "  - VISE is in $viseDir, but the mods folder is $Mods. VISE doesn't look for ViceHook there, so a clash is more likely." }
  Say '  - If the game crashes or the Durability tab is missing, uninstall.bat takes the mod out again.'
  if (-not (Confirm-It 'Install the mod anyway?' $false)) { Stop-Here 'nothing was changed.' }
}
if ($Launcher -and ((Test-File "$($Launcher.Folder)\larp_hal.dll") -or (Test-File "$($Launcher.Folder)\bin\larp_hal.dll"))) {
  Say ''; Say 'This LMB is version 0.9 or newer. The mod is tested with LMB 0.9.0.'
}
$needHook = -not (Test-File "$Mods\ViceHook.dll")
if (-not $needHook) {
  $info = (Get-Item -LiteralPath "$Mods\ViceHook.dll").VersionInfo; $have = $null
  if (-not $Force -and [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes("$Mods\ViceHook.dll")).Contains('vise_compat_vicehook_')) { Stop-Here "The ViceHook.dll in $Mods is VISE's stand-in, which can't run this mod's plugin. The real ViceHook has to be there. Nothing was changed." }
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
    Say ''; Say "ViceHook is not installed in $Mods. This mod needs it to run."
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
  Copy-Item -LiteralPath "$Here\crumple.asi" -Destination $Plugin -Force; Say "Added crumple.asi to $Mods"
  if ((Get-Sha $Plugin) -ne (Get-Sha "$Here\crumple.asi")) { Stop-Here 'crumple.asi was not copied right. A virus scanner may have stopped it.' }
  Set-Content -LiteralPath $Record -Encoding ASCII -Value "VI - Reinforced Vehicle Parts $Version, put here by its installer. Uninstall with: uninstall.bat"
  Remove-OldFiles
} finally { Remove-Item -LiteralPath $Work -Recurse -Force -ErrorAction SilentlyContinue }
Say ''
Say 'Installed. In the game: any mod shop > Bodywork > Durability.'
Say 'If the tab is missing, a message in the game says so, and ViceHook.log in the mods folder says more (lines with "durability").'
