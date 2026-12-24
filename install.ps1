# VI - Reinforced Vehicle Parts: installer
# Makes the mod's files from YOUR OWN copy of the game: it takes six small files out of the game's archives, applies the
# changes in "patches", and puts the results in your launcher's mods folder. The game's own files are never changed.
param(
  [string]$Game,       # the game folder, with game_scarlett_master.exe in it
  [string]$Mods,       # your launcher's mods folder, with ViceHook.dll in it
  [string]$Vicerpf,    # vicerpf.exe (it comes with ViceHook, in the vicerpf folder)
  [switch]$Uninstall,
  [switch]$Force       # go on although another mod has the same shop files or its own packs.rpf
)
$ErrorActionPreference = 'Stop'
$Name = 'vi-reinforced-vehicle-parts'
$Version = '0.11.0'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path

$Files = @(
  @{ File = '09ff881e99295558'; Archive = '382bc5c70ead9405'; Kind = 'catalog'; Loose = 'catalog_shop_sp'; Old = '4447aae240ce69cab0d41e73b75fbaf0e6b49bbf28084e1d7c21be69e763fc8a'; New = '4551ea6c86c11fa4977ac32d683bcd6d311098cd2b9e6398a487e4c981d29428' },
  @{ File = '6c515f365f7bdf08'; Archive = '323df7ea46ec4c21'; Kind = 'packs'; Loose = ''; Old = '717a52e0b179bbf69d17e1f9d8a330000bc6868a20069e616e0f0629a556d83b'; New = '53fc3e0238394924332272b48bd374304d7d77d2cc42fbb18ecff246f42fc3e3' },
  @{ File = '98e43f814d342b84'; Archive = 'eebba2e726efdce9'; Kind = 'catalog'; Loose = 'catalog_awards_sp'; Old = '024b415912b632bcd93ccc78755c89673e2377b48c23b20937038395768e95df'; New = '3d50bac8789ebe10831fc1e733e50ab3793b25897e42c5bb3b3668ffd965ced1' },
  @{ File = '9db3b26141d4e80c'; Archive = 'f2ff6f6f5c5564c9'; Kind = 'catalog'; Loose = 'catalog_sp'; Old = '604b1e3c6962a2826543e671f62472b92e0891b91a7ef2a6277cd27e9d461b8c'; New = 'ed41b1dd8dbc4d255d3125ede3d22d7b51ff24cbeee1e1a8912f525192a4a8d2' },
  @{ File = 'a2c9cfc80e5f57ee'; Archive = 'ed36eebb771017a2'; Kind = 'catalog'; Loose = 'catalog_price_sp'; Old = 'c5b515bfb5518ae2ba7b5b2700b3703ea95b37923f38ecf1b3621518e0691e8c'; New = '13b1c0624b1fc8eec21639ef3eaf03574d1faecd23c03a2a0c810e06b52f61a7' },
  @{ File = 'd5ad9b21ad36303a'; Archive = '323df7ea46ec4c21'; Kind = 'packs'; Loose = ''; Old = '1c7d9f8b75382dc44b97a815d5e7eb56b06fb281f66a4bcf410eec2173b49f64'; New = 'e3fb9c7bfb9f46669ccae287cff967731ddb7d930e207abf0a747cf8d12236e9' }
)

function Stop-Here([string]$Text) { Write-Host ''; Write-Host "STOPPED: $Text" -ForegroundColor Red; exit 1 }
function Say([string]$Text) { Write-Host $Text }
function Get-Sha([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLower() }
function Get-Answer([string]$Value, [string]$Question, [string]$MustHold) {
  while ($true) {
    if (-not $Value) { $Value = Read-Host $Question }
    $Value = "$Value".Trim().Trim('"').TrimEnd('\', '/')
    if (-not $Value) { Stop-Here 'nothing was typed.' }
    if (-not $MustHold -or (Test-Path -LiteralPath (Join-Path $Value $MustHold))) { return $Value }
    Stop-Here "$MustHold is not in $Value"
  }
}
function Invoke-Vicerpf([string[]]$Arguments, [string]$What) {
  & $script:Vicerpf @Arguments | Out-Host
  if ($LASTEXITCODE -ne 0) { Stop-Here "vicerpf could not $What (code $LASTEXITCODE)." }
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

Say "VI - Reinforced Vehicle Parts $Version"
$Game = Get-Answer $Game 'Game folder (the one with game_scarlett_master.exe)' 'game_scarlett_master.exe'
$Mods = Get-Answer $Mods "Your launcher's mods folder (the one with ViceHook.dll)" 'ViceHook.dll'
if (-not $Vicerpf) {
  foreach ($try in @((Join-Path $Here 'vicerpf.exe'), (Join-Path $Here 'vicerpf\vicerpf.exe'))) { if (Test-Path -LiteralPath $try) { $Vicerpf = $try } }
  if (-not $Vicerpf) { $found = Get-Command vicerpf.exe -ErrorAction SilentlyContinue; if ($found) { $Vicerpf = $found.Source } }
}
$Vicerpf = Get-Answer $Vicerpf "Full path of vicerpf.exe (in ViceHook's download, folder vicerpf)" ''
if (-not (Test-Path -LiteralPath $Vicerpf -PathType Leaf)) { Stop-Here "there is no file $Vicerpf" }
if (Get-Process -Name larp, vodka, victory, darner, game_scarlett_master -ErrorAction SilentlyContinue) { Stop-Here 'close the game and the launcher first.' }

$LooseDir = Join-Path $Mods "loose\$Name"
$ScriptDir = Join-Path $Mods 'scripts\durability-upgrades'
$Plugin = Join-Path $Mods 'crumple.asi'
$Exe = Join-Path $Game 'game_scarlett_master.exe'
$Record = Join-Path $Mods "$Name.txt"      # written by this installer: says that the files are ours

if ($Uninstall) {
  if (-not (Test-Path -LiteralPath $Record)) { Stop-Here "this installer has not put the mod in $Mods" }
  Invoke-Vicerpf @('mod', 'uninstall', '--exe', $Exe, '--mods', $Mods, $Game, $Name) 'take the vehicle parts out'
  foreach ($path in @($LooseDir, $ScriptDir, $Plugin, $Record)) { if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force } }
  Say 'Removed. Your saves were not touched.'; exit 0
}

if (-not ((Test-Path -LiteralPath (Join-Path $Mods 'ViceMenu.asi')) -or (Test-Path -LiteralPath (Join-Path $Mods 'ViceLua.asi')))) { Stop-Here "neither ViceMenu.asi nor ViceLua.asi is in $Mods. Install ViceHook first (its install.bat)." }
if (-not (Test-Path -LiteralPath (Join-Path $Mods 'vicerpf_mods.dll'))) { Stop-Here "the mod loader (vicerpf_mods.dll) is not in $Mods. README.md says how to get it." }
if (-not $Force) {
  if (-not (Test-Path -LiteralPath $Record)) {
    foreach ($path in @($ScriptDir, $Plugin)) { if (Test-Path -LiteralPath $path) { Stop-Here "$path is already there, and this installer did not put it there." } }
    $packs = Join-Path $Mods 'rpf\packs.rpf'
    if ((Test-Path -LiteralPath $packs)) {
      $listed = & $Vicerpf mod list --exe $Exe --mods $Mods --json | Out-String
      if ($listed -notmatch '"name"') { Stop-Here "$packs was put there by hand, by another mod. Installing would replace it. Use -Force if that is fine." }
    }
  }
  $loose = Join-Path $Mods 'loose'
  if (Test-Path -LiteralPath $loose) {
    $same = Get-ChildItem -LiteralPath $loose -Recurse -File | Where-Object { $_.Name -match '^catalog_(sp|price_sp|awards_sp|shop_sp)\.rpf$' -and -not $_.FullName.StartsWith($LooseDir, [StringComparison]::OrdinalIgnoreCase) }
    if ($same) { Stop-Here ("another mod changes the same shop files, and only one of the two can work:`n  " + (($same | ForEach-Object { $_.FullName }) -join "`n  ") + "`nUse -Force to install anyway.") }
  }
}
$drive = (Get-Item -LiteralPath $Mods).PSDrive
if ($drive -and $drive.Free -and $drive.Free -lt 12GB) { Stop-Here "the drive of the mods folder needs 12 GB free (about 5 GB stays in use)." }

$Work = Join-Path ([IO.Path]::GetTempPath()) ("$Name-" + [Guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Path $Work | Out-Null
try {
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
  Invoke-Vicerpf @('mod', 'install', '--exe', $Exe, '--mods', $Mods, $Game, $mod) 'install the vehicle parts'
  $data = Join-Path $LooseDir 'story000\data\itemdatabase'
  New-Item -ItemType Directory -Force -Path $data, $ScriptDir | Out-Null
  Copy-Item -Path (Join-Path $looseNew '*.rpf') -Destination $data -Force
  Copy-Item -Path (Join-Path $Here 'scripts\durability-upgrades\*') -Destination $ScriptDir -Force
  Copy-Item -LiteralPath (Join-Path $Here 'crumple.asi') -Destination $Plugin -Force
  Set-Content -LiteralPath $Record -Encoding ASCII -Value "VI - Reinforced Vehicle Parts $Version, put here by its installer. Uninstall with: uninstall.bat"
} finally { Remove-Item -LiteralPath $Work -Recurse -Force -ErrorAction SilentlyContinue }
Say ''
Say 'Installed. In the game: any mod shop > Bodywork > Durability.'
