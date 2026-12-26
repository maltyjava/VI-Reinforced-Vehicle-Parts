# VI - Reinforced Vehicle Parts: installer
# Makes the mod's files from YOUR OWN copy of the game: it takes six small files out of the game's archives, applies the
# changes in "patches", and puts the results in your launcher's mods folder. The game's own files are never changed.
# It can look for the game and your launchers itself, and offers to download ViceHook and the mod loader when they are
# missing: only from their authors' GitHub releases, and only the exact files listed below (checked by SHA-256).
param(
  [string]$Game,       # the game folder, with game_scarlett_master.exe in it
  [string]$Mods,       # your launcher's mods folder
  [string]$Vicerpf,    # vicerpf.exe, if you already have it
  [switch]$Uninstall,
  [switch]$Yes,        # answer yes to the scan and the downloads
  [switch]$Force,      # go on although another mod has the same shop files or its own packs.rpf
  [string]$SearchRoot, # look for the game and launchers here instead of on every drive ("D:\Games;E:\")
  [int]$Depth = 6      # how many folders deep to look
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$Name = 'vi-reinforced-vehicle-parts'
$Version = '0.11.4'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path

$Files = @(
  @{ File = '09ff881e99295558'; Archive = '382bc5c70ead9405'; Kind = 'catalog'; Loose = 'catalog_shop_sp'; Old = '4447aae240ce69cab0d41e73b75fbaf0e6b49bbf28084e1d7c21be69e763fc8a'; New = '4551ea6c86c11fa4977ac32d683bcd6d311098cd2b9e6398a487e4c981d29428' },
  @{ File = '6c515f365f7bdf08'; Archive = '323df7ea46ec4c21'; Kind = 'packs'; Loose = ''; Old = '717a52e0b179bbf69d17e1f9d8a330000bc6868a20069e616e0f0629a556d83b'; New = '53fc3e0238394924332272b48bd374304d7d77d2cc42fbb18ecff246f42fc3e3' },
  @{ File = '98e43f814d342b84'; Archive = 'eebba2e726efdce9'; Kind = 'catalog'; Loose = 'catalog_awards_sp'; Old = '024b415912b632bcd93ccc78755c89673e2377b48c23b20937038395768e95df'; New = '3d50bac8789ebe10831fc1e733e50ab3793b25897e42c5bb3b3668ffd965ced1' },
  @{ File = '9db3b26141d4e80c'; Archive = 'f2ff6f6f5c5564c9'; Kind = 'catalog'; Loose = 'catalog_sp'; Old = '604b1e3c6962a2826543e671f62472b92e0891b91a7ef2a6277cd27e9d461b8c'; New = 'ed41b1dd8dbc4d255d3125ede3d22d7b51ff24cbeee1e1a8912f525192a4a8d2' },
  @{ File = 'a2c9cfc80e5f57ee'; Archive = 'ed36eebb771017a2'; Kind = 'catalog'; Loose = 'catalog_price_sp'; Old = 'c5b515bfb5518ae2ba7b5b2700b3703ea95b37923f38ecf1b3621518e0691e8c'; New = '13b1c0624b1fc8eec21639ef3eaf03574d1faecd23c03a2a0c810e06b52f61a7' },
  @{ File = 'd5ad9b21ad36303a'; Archive = '323df7ea46ec4c21'; Kind = 'packs'; Loose = ''; Old = '1c7d9f8b75382dc44b97a815d5e7eb56b06fb281f66a4bcf410eec2173b49f64'; New = 'e3fb9c7bfb9f46669ccae287cff967731ddb7d930e207abf0a747cf8d12236e9' }
)

$HookVersion = '0.29.2'  # the ViceHook this mod is tested with
$ViseVersion = '0.9.9'   # the first VISE that is made to run next to the real ViceHook
$HookZip = @{ Url = 'https://github.com/0x000NULL/vicehook/releases/download/v0.29.2/ViceHook-0.29.2-windows-x64.zip'; Sha = 'b259d1b9e0b840665075d0ab5bfd0a53a9cb8e09b28ffa24d266009676b8dd56' }
$Loader = @{ Url = 'https://github.com/0x000NULL/vicerpf-modloader/releases/download/v0.2.6/vicerpf_mods.dll'; Sha = '39d4168ec53962440be1646e64f3c86f225d43780ff1a9c368ae4d6e8a11580a' }
# LMB needs a mod loader with a change that is in no release yet (https://github.com/0x000NULL/vicerpf-modloader/pull/1), so
# a build with it comes with this mod. "loader\README.md" says what it is made from.
$Bundled = @{ Path = "$Here\loader\vicerpf_mods.dll"; Sha = 'd0ee2f94493e75e1d9fb37d61c299aaa1ff3c43192287a6a28b115dc1a601bca' }
# the released mod loaders (0.1.0 to 0.2.7): with none of them this mod works in LMB
$ReleasedLoaders = '0d09b392b65ce32cadcd727a5a9a7bc158ed28572deb2f0e100a0cea0310ea69', '7914c16d3349c9a123355cc4f73e91dd1a6ff98d6b621649fe9865c31ba44de2',
  '6e7fdf778cfdf6bfda37163cb4cfe75550572338e2643a6ba6164bf11c8a008f', '342c9e718b0dc9620e2ac4603783f467f84d5818d8e1c18af46782f7485c58bb',
  '2726fcc232bed54659b34a2b39702d8ca5a6cbfeb3ddfaee63c2ecf7b0229473', '525e9577c5acf8c3c684839bbc1cc7c98d0941414545eeddd3ce821baecc4062',
  'e4d6ed852ab97eef9cec891f29a19dd342445b5a404b7e5f0015e3ff0d7bd7c5', '345c13d16087f68435574a35525fad9b110b6db51bbcfe0513bc300c277df789',
  '39d4168ec53962440be1646e64f3c86f225d43780ff1a9c368ae4d6e8a11580a', '16e38cc67bef19b324ff9493ecbf9af4e2be0d38d78164de951ebe27ca143424'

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
function Invoke-Vicerpf([string[]]$Arguments, [string]$What) {
  & $script:Vicerpf @Arguments | Out-Host
  if ($LASTEXITCODE -ne 0) { Stop-Here "vicerpf could not $What (code $LASTEXITCODE)." }
}
function Get-Download($What, [string]$Path) {
  Say "Downloading $($What.Url)"
  try {
    [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
    (New-Object Net.WebClient).DownloadFile($What.Url, $Path)
  } catch { Stop-Here "the download failed: $($_.Exception.GetBaseException().Message) Nothing was installed." }
  if ((Get-Sha $Path) -ne $What.Sha) { Stop-Here 'the downloaded file is not the expected one (its SHA-256 differs), so it was not used. Nothing was installed.' }
}

# old file + patch -> new file. A patch is "VIRV1", the old size, the new size, and steps: copy from the old file, or add.
function Convert-File([string]$OldPath, [string]$PatchPath, [string]$NewPath) {
  $old = [IO.File]::ReadAllBytes($OldPath); $patch = [IO.File]::ReadAllBytes($PatchPath)
  if ([Text.Encoding]::ASCII.GetString($patch, 0, 5) -ne 'VIRV1') { Stop-Here "$PatchPath is damaged." }
  if ([BitConverter]::ToUInt32($patch, 8) -ne $old.Length) { Stop-Here "$OldPath has another size than expected." }
  $new = New-Object byte[] ([BitConverter]::ToUInt32($patch, 12)); $at = 16; $to = 0
  while ($at -lt $patch.Length) {
    $n = [BitConverter]::ToUInt32($patch, $at); $at += 4
    if ($n -ge 2147483648) { $n = [int]($n - 2147483648); [Buffer]::BlockCopy($patch, $at, $new, $to, $n); $at += $n }
    else { $n = [int]$n; [Buffer]::BlockCopy($old, [int][BitConverter]::ToUInt32($patch, $at), $new, $to, $n); $at += 4 }
    $to += $n
  }
  if ($to -ne $new.Length) { Stop-Here "$PatchPath is damaged." }
  [IO.File]::WriteAllBytes($NewPath, $new)
}

# ---- finding the game and the launchers ----------------------------------------------------------------------------

function Test-Game([string]$Dir) { (Test-File "$Dir\game_scarlett_master.exe") -and (Test-File "$Dir\packs.rpf") }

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
function Find-Everything {
  $games = @(); $launchers = @(); $script:VodkaExtra = $null
  # what VODKA's launcher remembers
  $config = "$env:APPDATA\app.skuza.vodka\launcher-config.json"
  if (Test-File $config) {
    try {
      $paths = ([IO.File]::ReadAllText($config) | ConvertFrom-Json).paths
      if ($paths.modsDir) { $script:VodkaExtra = Get-Clean $paths.modsDir }
      if ($paths.gameDir -and (Test-Game (Get-Clean $paths.gameDir))) { $games += Get-Clean $paths.gameDir }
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
    if ([IO.File]::Exists("$dir\game_scarlett_master.exe") -and (Test-Game $dir)) { $games += Get-Clean $dir; continue }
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
  @{ Games = @($games | Sort-Object -Unique); Launchers = @($byMods.Values) }
}
function Get-State($Launcher) {
  if (Test-File "$($Launcher.Mods)\$Name.txt") { 'this mod is installed' } elseif (Test-File "$($Launcher.Mods)\ViceHook.dll") { 'has ViceHook' } else { 'no ViceHook yet' }
}

# ---- what to do ----------------------------------------------------------------------------------------------------

Say "VI - Reinforced Vehicle Parts $Version"
if (Get-Process -Name larp, vodka, victory, darner, game_scarlett_master, larp-launcher, vodka-launcher -ErrorAction SilentlyContinue) { Stop-Here 'close the game and the launcher first.' }
$Launcher = $null; $Found = $null
if (-not ($Game -and $Mods)) {
  if (Confirm-It 'Scan this PC for the game and your launchers?') {
    $Found = Find-Everything
    if (-not $Game) {
      if ($Found.Games.Count -eq 1) { $Game = $Found.Games[0]; Say "Game found: $Game" }
      elseif ($Found.Games.Count) { $Game = Select-One 'The game is in more than one folder. Which one?' $Found.Games { param($g) $g } }
      else { Say 'The game was not found.' }
    }
    if (-not $Mods) {
      $list = @($Found.Launchers); if ($Uninstall) { $list = @($list | Where-Object { Test-File "$($_.Mods)\$Name.txt" }) }
      if ($list.Count -eq 1) { $Launcher = $list[0]; Say "Launcher found: $($Launcher.Label), mods folder $($Launcher.Mods) ($(Get-State $Launcher))" }
      elseif ($list.Count) {
        $title = if ($Uninstall) { 'Remove the mod from which launcher?' } else { 'Install the mod to which launcher?' }
        $Launcher = Select-One $title $list { param($l) "$($l.Label): $($l.Mods) ($(Get-State $l))" }
      } else { Say $(if ($Uninstall) { 'No launcher has this mod.' } else { 'No launcher was found.' }) }
      if ($Launcher) { $Mods = $Launcher.Mods }
    }
  }
}
if (-not $Game) { $Game = Read-Host 'Game folder (the one with game_scarlett_master.exe)' }
$Game = Get-Clean $Game
if (-not $Game) { Stop-Here 'no game folder was given.' }
if (-not (Test-File "$Game\game_scarlett_master.exe")) { Stop-Here "game_scarlett_master.exe is not in $Game" }
if (-not $Mods) { $Mods = Read-Host "Your launcher's mods folder" }
$Mods = Get-Clean $Mods
if (-not $Mods) { Stop-Here 'no mods folder was given.' }
foreach ($exe in 'vodka.exe', 'larp.exe', 'bin\larp.exe') { if (-not $Launcher -and (Test-File "$Mods\$exe")) { $Launcher = Get-Launcher "$Mods\$exe"; $Mods = $Launcher.Mods; Say "That is the launcher's own folder. Its mods folder is $Mods" } }
if (Test-File "$Mods\game_scarlett_master.exe") { Stop-Here "$Mods is the game folder. The mods folder belongs to your launcher." }
if (-not $Launcher) { foreach ($exe in 'vodka.exe', 'larp.exe', 'bin\larp.exe') { $try = Join-Path (Split-Path $Mods) $exe; if (-not $Launcher -and (Test-File $try)) { $Launcher = Get-Launcher $try } } }
if (-not (Test-Dir $Mods)) {
  if ($Uninstall -or -not (Test-Dir (Split-Path $Mods))) { Stop-Here "there is no folder $Mods" }
  if (-not $Launcher -and -not (Confirm-It "There is no folder $Mods. Make it?")) { Stop-Here 'nothing was changed.' }
}

$LooseDir = Join-Path $Mods "loose\$Name"
$ScriptDir = Join-Path $Mods 'scripts\durability-upgrades'
$Plugin = Join-Path $Mods 'crumple.asi'
$Exe = Join-Path $Game 'game_scarlett_master.exe'
$Record = Join-Path $Mods "$Name.txt"      # written by this installer: says that the files are ours

if ($Uninstall -and -not (Test-File $Record)) { Stop-Here "this installer has not put the mod in $Mods" }
if (-not $Uninstall) {
  if (-not $Force) {
    if (-not (Test-File $Record)) {
      foreach ($path in @($ScriptDir, $Plugin)) { if (Test-Path -LiteralPath $path) { Stop-Here "$path is already there, and this installer did not put it there." } }
      if ((Test-File "$Mods\rpf\packs.rpf") -and -not ((Test-File "$Mods\vicerpf\mods.json") -and ([IO.File]::ReadAllText("$Mods\vicerpf\mods.json") -match '"name"'))) {
        Stop-Here "$Mods\rpf\packs.rpf was put there by hand, by another mod. Installing would replace it. Use -Force if that is fine."
      }
    }
    if (Test-Dir "$Mods\loose") {
      $same = Get-ChildItem -LiteralPath "$Mods\loose" -Recurse -File | Where-Object { $_.Name -match '^catalog_(sp|price_sp|awards_sp|shop_sp)\.rpf$' -and -not $_.FullName.StartsWith($LooseDir, [StringComparison]::OrdinalIgnoreCase) }
      if ($same) { Stop-Here ("another mod changes the same shop files, and only one of the two can work:`n  " + (($same | ForEach-Object { $_.FullName }) -join "`n  ") + "`nUse -Force to install anyway.") }
    }
  }
  $free = $null; try { $free = (New-Object IO.DriveInfo ([IO.Path]::GetPathRoot([IO.Path]::GetFullPath($Mods)))).AvailableFreeSpace } catch { }
  if ($null -ne $free -and $free -lt 6GB) { Stop-Here "the drive of the mods folder needs 6 GB free (about 5 GB stays in use)." }
}

# ---- ViceHook, the mod loader and vicerpf.exe ------------------------------------------------------------------------

if (-not $Vicerpf) {
  if (Test-File "$Here\vicerpf\vicerpf.exe") { $Vicerpf = "$Here\vicerpf\vicerpf.exe" }
  else { $path = Get-Command vicerpf.exe -ErrorAction SilentlyContinue; if ($path) { $Vicerpf = $path.Source } }
}
$Vicerpf = Get-Clean $Vicerpf
if ($Vicerpf -and -not (Test-File $Vicerpf)) { Stop-Here "there is no file $Vicerpf" }
$needHook = $false; $needLoader = $false; $oldLoader = $false; $needTool = -not $Vicerpf
if (-not $Uninstall) {
  $needHook = -not (Test-File "$Mods\ViceHook.dll")
  $needLoader = -not (Test-File "$Mods\vicerpf_mods.dll")
  $viseDir = if ($Launcher -and $Launcher.Vise) { $Launcher.Vise } else { Find-Vise (Split-Path $Mods) }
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
  if (-not $needHook) {
    $info = (Get-Item -LiteralPath "$Mods\ViceHook.dll").VersionInfo; $have = $null
    if (-not $Force -and [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes("$Mods\ViceHook.dll")).Contains('vise_compat_vicehook_')) { Stop-Here "The ViceHook.dll in $Mods is VISE's stand-in, which can't run this mod's plugin. The real ViceHook has to be there. Nothing was changed." }
    if (-not ($info.ProductName -eq 'ViceHook' -and [version]::TryParse("$($info.FileVersion)", [ref]$have) -and $have -ge [version]$HookVersion)) {
      Say ''; Say "The ViceHook.dll in $Mods is $(if ($have) { "version $have" } else { 'not an official build' }). This mod is made for ViceHook $HookVersion or newer: https://github.com/0x000NULL/vicehook/releases"
      if (-not (Confirm-It 'Go on anyway?' $false)) { Stop-Here 'update ViceHook first. Nothing was changed.' }
    }
  }
  # VODKA and the launchers that load the game after the mods work with the released loader. larp and LMB get the build
  # that comes with this mod, and so does a launcher this installer doesn't know: it works with both kinds.
  $useBundled = -not ($Launcher -and $Launcher.Label -in 'VODKA', 'VIctory', 'darner')
  if ($useBundled -and (-not (Test-File $Bundled.Path) -or (Get-Sha $Bundled.Path) -ne $Bundled.Sha)) { Stop-Here 'loader\vicerpf_mods.dll is missing or damaged in this download. Unpack the zip again. A virus scanner may have removed it.' }
  if ($Launcher -and ((Test-File "$($Launcher.Folder)\larp_hal.dll") -or (Test-File "$($Launcher.Folder)\bin\larp_hal.dll"))) {
    Say ''; Say 'This LMB is version 0.9 or newer. It runs the game in a new way, and this mod has not been tested with it. It may do nothing, or stop the game from starting.'
    Say 'LMB 0.8.1 is the version this mod is tested with.'
    if (-not (Confirm-It 'Install the mod anyway?' $false)) { Stop-Here 'nothing was changed.' }
  }
  if ($useBundled -and -not $needLoader -and $ReleasedLoaders -contains (Get-Sha "$Mods\vicerpf_mods.dll")) {
    Say ''; Say "The mod loader in $Mods (vicerpf_mods.dll) is a released one. With it the Durability tab doesn't show up in LMB."
    if (-not (Confirm-It 'Replace it with the build that comes with this mod? The old one is kept as vicerpf_mods.dll.old.')) { Stop-Here 'nothing was changed.' }
    $oldLoader = $true
  }
}
$missing = @()
if ($needHook) { $missing += "ViceHook $HookVersion, which runs the mod" }
if ($needLoader -and -not $useBundled) { $missing += 'the vicerpf mod loader 0.2.6, which hands the changed files to the game' }
if ($needTool) { $missing += "vicerpf.exe, the archive tool this installer uses (comes with ViceHook $HookVersion)" }

$Work = Join-Path ([IO.Path]::GetTempPath()) ("$Name-" + [Guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Path $Work | Out-Null
try {
  $add = @()  # files to put in the mods folder at the end, when everything else has worked
  if ($missing) {
    Say ''; Say $(if ($needHook) { "ViceHook is not installed in $Mods. Missing:" } else { 'Missing:' }); foreach ($m in $missing) { Say "  - $m" }
    if (-not (Confirm-It "Download $(if ($missing.Count -gt 1) { 'them' } else { 'it' }) from GitHub (github.com/0x000NULL, up to 16 MB)$(if ($needHook -or ($needLoader -and -not $useBundled)) { ' and install' })?")) {
      Stop-Here 'nothing was changed. README.md says how to install them by hand.'
    }
    if ($needHook -or $needTool) {
      Get-Download $HookZip "$Work\hook.zip"
      Add-Type -AssemblyName System.IO.Compression.FileSystem
      $zip = [IO.Compression.ZipFile]::OpenRead("$Work\hook.zip")
      try {
        $take = @(); if ($needHook) { $take += 'bin/ViceHook.dll' }
        if ($needTool) { $take += 'vicerpf/vicerpf.exe', 'vicerpf/LICENSE', 'vicerpf/THIRD_PARTY_NOTICES.md'; New-Item -ItemType Directory -Force -Path "$Here\vicerpf" | Out-Null }
        foreach ($t in $take) {
          $entry = $zip.Entries | Where-Object { $_.FullName.Replace('\', '/') -eq $t } | Select-Object -First 1
          if (-not $entry) { Stop-Here "$t is not in ViceHook's download. Nothing was installed." }
          $to = if ($t -like 'bin/*') { "$Work\$($entry.Name)" } else { "$Here\vicerpf\$($entry.Name)" }
          [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $to, $true)
          if ($t -like 'bin/*') { $add += $to }
        }
      } finally { $zip.Dispose() }
      if ($needTool) { $Vicerpf = "$Here\vicerpf\vicerpf.exe" }
    }
    if ($needLoader -and -not $useBundled) { Get-Download $Loader "$Work\vicerpf_mods.dll"; $add += "$Work\vicerpf_mods.dll" }
  }
  if ($needLoader -and $useBundled -or $oldLoader) { $add += $Bundled.Path }

  if ($Uninstall) {
    Invoke-Vicerpf @('mod', 'uninstall', '--exe', $Exe, '--mods', $Mods, $Game, $Name) 'take the vehicle parts out'
    foreach ($path in @($LooseDir, $ScriptDir, $Plugin, $Record)) { if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force } }
    Say 'Removed. Your saves were not touched, and ViceHook and the mod loader are still there.'; exit 0
  }

  $mod = Join-Path $Work 'mod'; $looseNew = Join-Path $Work 'loose'
  $inner = Join-Path $mod 'packs.rpf\323df7ea46ec4c21.rpf'
  New-Item -ItemType Directory -Force -Path $inner, $looseNew | Out-Null
  foreach ($f in $Files) {
    $from = if ($f.Kind -eq 'packs') { "$Game\packs.rpf\$($f.Archive).rpf" } else { "$Game\pack\story000\story000.rpf\$($f.Archive).rpf" }
    Say "Taking $($f.File) out of the game..."
    $out = Join-Path $Work "x-$($f.File)"
    Invoke-Vicerpf @('extract', '--exe', $Exe, '-p', "$($f.File).zmt", '-o', $out, $from) 'read the game'
    $old = Get-ChildItem -LiteralPath $out -Recurse -File -Filter "$($f.File).zmt" | Select-Object -First 1
    if (-not $old) { Stop-Here "$($f.File) is not in this game version." }
    if ((Get-Sha $old.FullName) -ne $f.Old) { Stop-Here "$($f.File) is not the one of game version 1.0.2.1, so the changes don't fit. Nothing was installed." }
    $new = if ($f.Kind -eq 'packs') { Join-Path $inner "$($f.File).zmt" } else { Join-Path $Work "$($f.File).zmt" }
    Convert-File $old.FullName (Join-Path $Here "patches\$($f.File).patch") $new
    if ((Get-Sha $new) -ne $f.New) { Stop-Here "$($f.File) came out wrong. Nothing was installed." }
    if ($f.Kind -eq 'catalog') {
      $small = Join-Path $Work "a-$($f.File)"
      Invoke-Vicerpf @('extract', '--exe', $Exe, '-p', "$($f.Archive).rpf", '-o', $small, "$Game\pack\story000\story000.rpf") 'read the game'
      $archive = Get-ChildItem -LiteralPath $small -Recurse -File -Filter "$($f.Archive).rpf" | Select-Object -First 1
      Invoke-Vicerpf @('replace', '--exe', $Exe, '--out', (Join-Path $looseNew "$($f.Loose).rpf"), "$($archive.FullName)\$($f.File).zmt", $new) 'write a shop file'
    }
  }
  Say 'Building the vehicle parts (about 5 GB, this can take a minute)...'
  Invoke-Vicerpf @('mod', 'init', '--exe', $Exe, '--name', $Name, '--version', $Version, '--game', $Game, $mod) 'describe the mod'
  New-Item -ItemType Directory -Force -Path $Mods | Out-Null
  Invoke-Vicerpf @('mod', 'install', '--exe', $Exe, '--mods', $Mods, $Game, $mod) 'install the vehicle parts'
  if ($add -like '*vicerpf_mods.dll' -and -not (Test-File "$Mods\vicerpf_mods.dll")) { Say 'If there is a warning above that the mod loader is missing: that is fine, it is added now.' }
  $data = Join-Path $LooseDir 'story000\data\itemdatabase'
  New-Item -ItemType Directory -Force -Path $data | Out-Null
  Copy-Item -Path (Join-Path $looseNew '*.rpf') -Destination $data -Force
  if (Test-Path -LiteralPath $ScriptDir) { Remove-Item -LiteralPath $ScriptDir -Recurse -Force }  # up to 0.11.3 a script gave the names
  Copy-Item -LiteralPath (Join-Path $Here 'crumple.asi') -Destination $Plugin -Force
  if ($oldLoader) { Move-Item -LiteralPath "$Mods\vicerpf_mods.dll" -Destination "$Mods\vicerpf_mods.dll.old" -Force }
  foreach ($file in $add) { Copy-Item -LiteralPath $file -Destination $Mods; Say "Added $(Split-Path $file -Leaf) to the mods folder" }
  Set-Content -LiteralPath $Record -Encoding ASCII -Value "VI - Reinforced Vehicle Parts $Version, put here by its installer. Uninstall with: uninstall.bat"
} finally { Remove-Item -LiteralPath $Work -Recurse -Force -ErrorAction SilentlyContinue }
Say ''
Say "Installed in $Mods. In the game: any mod shop > Bodywork > Durability."
Say 'If the tab is missing, a message in the game says so, and ViceHook.log in the mods folder says more (lines with "durability").'
