#Requires -Version 5.1
<#
.SYNOPSIS
  Install, switch and remove the NFS Heat DLSS bridge.

.DESCRIPTION
  heat-dlss.ps1 install   [-GamePath <dir>] [-NrDll <nvngx_dlssnr.dll>] [-Mode final|taa] [-Force]
  heat-dlss.ps1 uninstall [-GamePath <dir>]
  heat-dlss.ps1 status    [-GamePath <dir>]
  heat-dlss.ps1 mode-final | mode-taa     switch the bridge variant (game closed)
  heat-dlss.ps1 nr-on | nr-off            DLSS 5 Neural Rendering on/off (takes effect on the next game start)

  install downloads Ultimate ASI Loader, OptiScaler-NR and NVIDIA's nvngx_dlss.dll from their GitHub releases,
  checks every file against the SHA-256 in manifest.json, and copies them with the bridge into the game folder.
  Nothing already in the game folder is overwritten. uninstall removes exactly the files install wrote.

  DLSS 5 Neural Rendering needs nvngx_dlssnr.dll, which this project does not download or ship. Pass it with -NrDll.
  Without it the bridge runs DLAA only.
#>
[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [ValidateSet('install', 'uninstall', 'status', 'mode-final', 'mode-taa', 'nr-on', 'nr-off')]
    [string]$Command = 'status',
    [string]$GamePath,
    [string]$NrDll,
    [ValidateSet('final', 'taa')][string]$Mode,
    [switch]$Force,
    [string]$ProfilePath   # override for testing; default is the game's settings file in Documents
)
Set-StrictMode -Version 2
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Root = $PSScriptRoot
$Manifest = Get-Content -LiteralPath (Join-Path $Root 'manifest.json') -Raw | ConvertFrom-Json
$StateName = 'HeatDlssBridge.install.json'
$Variants = @{ taa = 'HeatDlssBridge.asi'; final = 'HeatDlssBridgeFinal.asi' }

function Get-Sha([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash }

function Find-Game {
    if ($GamePath) { return (Resolve-Path -LiteralPath $GamePath).Path.TrimEnd('\') }
    $candidates = New-Object System.Collections.Generic.List[string]
    $steam = (Get-ItemProperty -Path 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
    if ($steam) {
        $libs = @($steam)
        $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'
        if (Test-Path -LiteralPath $vdf) {
            foreach ($m in [regex]::Matches((Get-Content -LiteralPath $vdf -Raw), '"path"\s+"([^"]+)"')) { $libs += $m.Groups[1].Value -replace '\\\\', '\' }
        }
        foreach ($lib in $libs | Select-Object -Unique) {
            $acf = Join-Path $lib "steamapps\appmanifest_$($Manifest.game.steamAppId).acf"
            if (Test-Path -LiteralPath $acf) {
                $dir = [regex]::Match((Get-Content -LiteralPath $acf -Raw), '"installdir"\s+"([^"]+)"').Groups[1].Value
                if ($dir) { $candidates.Add((Join-Path $lib "steamapps\common\$dir")) }
            }
        }
    }
    foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\EA Games\Need for Speed Heat', 'HKLM:\SOFTWARE\EA Games\Need for Speed Heat') {
        $dir = (Get-ItemProperty -Path $key -ErrorAction SilentlyContinue).'Install Dir'
        if ($dir) { $candidates.Add($dir.TrimEnd('\')) }
    }
    foreach ($c in $candidates) { if (Test-Path -LiteralPath (Join-Path $c $Manifest.game.exe)) { return $c } }
    throw 'Need for Speed Heat not found. Pass the game folder with -GamePath.'
}

function Assert-GameClosed([string]$Game) {
    $exe = Join-Path $Game $Manifest.game.exe
    if (Get-Process -Name ([IO.Path]::GetFileNameWithoutExtension($exe)) -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }) {
        throw 'Close the game first.'
    }
}

function Read-State([string]$Game) {
    $p = Join-Path $Game $StateName
    if (Test-Path -LiteralPath $p) { return Get-Content -LiteralPath $p -Raw | ConvertFrom-Json }
    $null
}

function Get-Download([string]$Name) {
    $item = $Manifest.downloads.$Name
    $cache = Join-Path $env:LOCALAPPDATA 'HeatDlssBridge\cache'
    New-Item -ItemType Directory -Force -Path $cache | Out-Null
    $file = Join-Path $cache ([IO.Path]::GetFileName(([Uri]$item.url).AbsolutePath))
    if (-not (Test-Path -LiteralPath $file) -or (Get-Sha $file) -ne $item.sha256) {
        Write-Host "Downloading $($item.url)"
        Invoke-WebRequest -Uri $item.url -OutFile $file -UseBasicParsing
        if ((Get-Sha $file) -ne $item.sha256) { Remove-Item -LiteralPath $file; throw "Checksum mismatch: $($item.url)" }
    }
    $file
}

function Expand-Member([string]$Zip, [string]$Prefix, [string]$Destination) {
    # Extract one entry (or every entry under a folder prefix ending in '/') from a zip.
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $z = [IO.Compression.ZipFile]::OpenRead($Zip)
    try {
        $hits = 0
        foreach ($e in $z.Entries) {
            $n = $e.FullName -replace '\\', '/'
            if ($Prefix.EndsWith('/')) { if (-not $n.StartsWith($Prefix) -or $n.EndsWith('/')) { continue } ; $rel = $n.Substring($Prefix.Length) }
            elseif ($n -ne $Prefix) { continue } else { $rel = '' }
            $out = if ($rel) { Join-Path $Destination ($rel -replace '/', '\') } else { $Destination }
            New-Item -ItemType Directory -Force -Path (Split-Path $out) | Out-Null
            [IO.Compression.ZipFileExtensions]::ExtractToFile($e, $out, $true)
            $hits++
        }
        if (-not $hits) { throw "$Prefix not found in $Zip" }
    }
    finally { $z.Dispose() }
}

function Set-IniValues([string]$Ini, $Values) {
    $text = [IO.File]::ReadAllText($Ini)
    foreach ($p in $Values.PSObject.Properties) {
        $section, $key = $p.Name.Split('.', 2)
        $s = [regex]::Match($text, '(?m)^\[' + [regex]::Escape($section) + '\]\s*$')
        if (-not $s.Success) { throw "OptiScaler.ini has no [$section]" }
        $next = [regex]::Match($text.Substring($s.Index + $s.Length), '(?m)^\[')
        $end = if ($next.Success) { $s.Index + $s.Length + $next.Index } else { $text.Length }
        $body = $text.Substring($s.Index, $end - $s.Index)
        $line = [regex]::Match($body, '(?m)^' + [regex]::Escape($key) + '=[^\r\n]*')
        if (-not $line.Success) { throw "OptiScaler.ini has no $key in [$section]" }
        $body = $body.Substring(0, $line.Index) + "$key=$($p.Value)" + $body.Substring($line.Index + $line.Length)
        $text = $text.Substring(0, $s.Index) + $body + $text.Substring($end)
    }
    [IO.File]::WriteAllText($Ini, $text, (New-Object Text.UTF8Encoding $false))
}

function Get-IniValue([string]$Ini, [string]$Section, [string]$Key) {
    $text = [IO.File]::ReadAllText($Ini)
    $s = [regex]::Match($text, '(?m)^\[' + [regex]::Escape($Section) + '\]\s*$')
    if (-not $s.Success) { return $null }
    $m = [regex]::new('(?m)^' + [regex]::Escape($Key) + '=([^\r\n]*)').Match($text, $s.Index)
    if ($m.Success) { $m.Groups[1].Value } else { $null }
}

function Get-ProfilePath { if ($ProfilePath) { return $ProfilePath }; Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Need for Speed Heat\settings\PROFILEOPTIONS_profile' }

function Get-Mode([string]$Game) {
    $asi = Join-Path $Game 'HeatDlssBridge.asi'
    if (-not (Test-Path -LiteralPath $asi)) { return 'not installed' }
    $h = Get-Sha $asi
    foreach ($k in $Variants.Keys) { $b = Join-Path $Root "bin\$($Variants[$k])"; if ((Test-Path -LiteralPath $b) -and (Get-Sha $b) -eq $h) { return $k } }
    'unknown'
}

function Install-Bridge {
    $game = Find-Game
    Assert-GameClosed $game
    if (Read-State $game) { throw "Already installed in $game. Run uninstall first." }

    $gpus = @(Get-CimInstance Win32_VideoController | ForEach-Object { $_.Name })
    if (-not ($gpus -match 'NVIDIA.*RTX') -and -not $Force) { throw "DLSS needs an NVIDIA RTX GPU (found: $($gpus -join ', ')). -Force skips this check." }

    $owned = 'd3d11.dll', 'dxgi.dll', 'OptiScaler.ini', 'OptiScaler', 'nvngx_dlss.dll', 'nvngx_dlssnr.dll', 'HeatDlssBridge.asi'
    $foreign = @($owned | Where-Object { Test-Path -LiteralPath (Join-Path $game $_) })
    if ($foreign) { throw "These files are already in the game folder and belong to another mod: $($foreign -join ', '). Remove them first." }

    foreach ($p in $Manifest.payload.PSObject.Properties) {
        $f = Join-Path $Root $p.Name
        if (-not (Test-Path -LiteralPath $f)) { throw "Missing $($p.Name). Download the release zip or run build.cmd." }
        if ((Get-Sha $f) -ne $p.Value) { Write-Warning "$($p.Name) is not the v$($Manifest.version) release build (self-built?)." }
    }

    $nr = $false
    if ($NrDll) {
        $NrDll = (Resolve-Path -LiteralPath $NrDll).Path
        $ver = (Get-Item -LiteralPath $NrDll).VersionInfo
        if ($ver.ProductName -notmatch 'DLSSNR' -or $ver.FileVersion -notmatch '^310') { throw "$NrDll is not an nvngx_dlssnr.dll 310.x ($($ver.ProductName) $($ver.FileVersion))." }
        $known = $Manifest.knownNrDlls.(Get-Sha $NrDll)
        if ($known) { Write-Host "nvngx_dlssnr.dll: $known" } else { Write-Warning "nvngx_dlssnr.dll is not a build this release was checked against; NR may not start." }
        $signed = (Get-AuthenticodeSignature -LiteralPath $NrDll).Status -eq 'Valid'
        if ($signed -and -not ($gpus -match 'RTX 50')) {
            Write-Warning "This is NVIDIA's signed NR runtime, which only runs on RTX 50. On RTX 20/30/40 build the compatibility DLL with openNR (see README)."
        }
        $nr = $true
    }
    if (-not $Mode) { $Mode = if ($nr) { 'final' } else { 'taa' } }

    $ual = Get-Download 'asiLoader'
    $opti = Get-Download 'optiscalerNr'
    $dlss = Get-Download 'dlss'
    if ((Get-AuthenticodeSignature -LiteralPath $dlss).Status -ne 'Valid') { throw 'nvngx_dlss.dll signature is not valid.' }

    $state = [ordered]@{ format = 1; version = $Manifest.version; game = $game; files = @(); profile = $null }
    $statePath = Join-Path $game $StateName
    function Save-State { $state | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $statePath -Encoding UTF8 }
    function Add-Owned([string]$Path) { $state.files += [ordered]@{ path = $Path; sha256 = $(if (Test-Path -LiteralPath $Path -PathType Leaf) { Get-Sha $Path } else { $null }) }; Save-State }
    Save-State

    Expand-Member $ual $Manifest.downloads.asiLoader.member (Join-Path $game 'd3d11.dll')
    if ((Get-Sha (Join-Path $game 'd3d11.dll')) -ne $Manifest.downloads.asiLoader.memberSha256) { throw 'Unexpected ASI loader build.' }
    Add-Owned (Join-Path $game 'd3d11.dll')

    Expand-Member $opti $Manifest.downloads.optiscalerNr.member (Join-Path $game 'dxgi.dll')
    if ((Get-Sha (Join-Path $game 'dxgi.dll')) -ne $Manifest.downloads.optiscalerNr.memberSha256) { throw 'Unexpected OptiScaler build.' }
    Add-Owned (Join-Path $game 'dxgi.dll')
    Expand-Member $opti 'OptiScaler/' (Join-Path $game 'OptiScaler')
    Expand-Member $opti 'LICENSE' (Join-Path $game 'OptiScaler\LICENSE')
    Add-Owned (Join-Path $game 'OptiScaler')
    $ini = Join-Path $game 'OptiScaler.ini'
    Expand-Member $opti 'OptiScaler.ini' $ini
    Set-IniValues $ini $Manifest.optiscalerIni.common
    Set-IniValues $ini $(if ($nr) { $Manifest.optiscalerIni.nrOn } else { $Manifest.optiscalerIni.nrOff })
    Add-Owned $ini

    Copy-Item -LiteralPath $dlss -Destination (Join-Path $game 'nvngx_dlss.dll')
    Add-Owned (Join-Path $game 'nvngx_dlss.dll')
    if ($nr) { Copy-Item -LiteralPath $NrDll -Destination (Join-Path $game 'nvngx_dlssnr.dll'); Add-Owned (Join-Path $game 'nvngx_dlssnr.dll') }

    Copy-Item -LiteralPath (Join-Path $Root "bin\$($Variants[$Mode])") -Destination (Join-Path $game 'HeatDlssBridge.asi')
    Add-Owned (Join-Path $game 'HeatDlssBridge.asi')

    # The bridge needs the game's TAA (AntiAliasingPost 2) at 100% resolution scale (DLAA renders at output size).
    $profile = Get-ProfilePath
    if (Test-Path -LiteralPath $profile) {
        $text = [IO.File]::ReadAllText($profile); $original = [ordered]@{}
        foreach ($p in $Manifest.gameProfile.PSObject.Properties) {
            $rx = '(?m)^' + [regex]::Escape($p.Name) + ' ([^\r\n]+)'
            $m = [regex]::Match($text, $rx)
            if ($m.Success -and $m.Groups[1].Value -ne $p.Value) { $original[$p.Name] = $m.Groups[1].Value; $text = [regex]::Replace($text, $rx, "$($p.Name) $($p.Value)") }
        }
        if ($original.Count) {
            Copy-Item -LiteralPath $profile -Destination (Join-Path $game 'HeatDlssBridge.profile.backup') -Force
            [IO.File]::WriteAllText($profile, $text, (New-Object Text.UTF8Encoding $false))
            $state.profile = [ordered]@{ path = $profile; original = $original }
            Write-Host "Game settings changed: anti-aliasing TAA, resolution scale 100%."
        }
    }
    else { Write-Warning 'Game settings not found. In the game set Anti-aliasing to TAA and Resolution Scale to 100%.' }
    $state.complete = $true
    Save-State
    "Installed in $game. Mode: $Mode. Neural Rendering: $(if ($nr) { 'on' } else { 'off (no -NrDll)' })."
}

function Uninstall-Bridge {
    $game = Find-Game
    Assert-GameClosed $game
    $state = Read-State $game
    if (-not $state) { throw "No installation record in $game." }
    foreach ($f in @($state.files)) {
        if (-not (Test-Path -LiteralPath $f.path)) { continue }
        $leaf = Split-Path $f.path -Leaf
        if ($f.sha256 -and $leaf -notin 'OptiScaler.ini', 'HeatDlssBridge.asi' -and (Get-Sha $f.path) -ne $f.sha256) {
            Write-Warning "$($f.path) changed since install; left in place."
            continue
        }
        Remove-Item -LiteralPath $f.path -Recurse -Force
    }
    if ($state.profile -and (Test-Path -LiteralPath $state.profile.path)) {
        $text = [IO.File]::ReadAllText($state.profile.path)
        foreach ($p in $state.profile.original.PSObject.Properties) {
            $text = [regex]::Replace($text, '(?m)^' + [regex]::Escape($p.Name) + ' [^\r\n]+', "$($p.Name) $($p.Value)")
        }
        [IO.File]::WriteAllText($state.profile.path, $text, (New-Object Text.UTF8Encoding $false))
        Remove-Item -LiteralPath (Join-Path $game 'HeatDlssBridge.profile.backup') -ErrorAction SilentlyContinue
    }
    Remove-Item -LiteralPath (Join-Path $game $StateName)
    "Removed from $game. OptiScaler.log and heat-shader-probe-*.log, if any, are left for reference."
}

function Show-Status {
    $game = Find-Game
    $state = Read-State $game
    "Game: $game"
    "Installed: $(if ($state) { "yes (v$($state.version))" } else { 'no' })"
    "Mode: $(Get-Mode $game)"
    $ini = Join-Path $game 'OptiScaler.ini'
    if (Test-Path -LiteralPath $ini) { "Neural Rendering: $(Get-IniValue $ini 'DlssNr' 'Enabled')" }
}

function Set-Variant([string]$Variant) {
    $game = Find-Game
    Assert-GameClosed $game
    if (-not (Read-State $game)) { throw 'Not installed.' }
    if ((Get-Mode $game) -eq 'unknown') { throw 'HeatDlssBridge.asi is not one of this release''s builds.' }
    Copy-Item -LiteralPath (Join-Path $Root "bin\$($Variants[$Variant])") -Destination (Join-Path $game 'HeatDlssBridge.asi') -Force
    "Mode: $Variant"
}

function Set-Nr([bool]$On) {
    $game = Find-Game
    $ini = Join-Path $game 'OptiScaler.ini'
    if (-not (Read-State $game)) { throw 'Not installed.' }
    if ($On -and -not (Test-Path -LiteralPath (Join-Path $game 'nvngx_dlssnr.dll'))) { throw 'nvngx_dlssnr.dll is not installed. Reinstall with -NrDll.' }
    Set-IniValues $ini $(if ($On) { $Manifest.optiscalerIni.nrOn } else { $Manifest.optiscalerIni.nrOff })
    "Neural Rendering: $(if ($On) { 'on' } else { 'off' }). Restart the game if it is running."
}

switch ($Command) {
    'install' { Install-Bridge }
    'uninstall' { Uninstall-Bridge }
    'status' { Show-Status }
    'mode-final' { Set-Variant 'final' }
    'mode-taa' { Set-Variant 'taa' }
    'nr-on' { Set-Nr $true }
    'nr-off' { Set-Nr $false }
}
