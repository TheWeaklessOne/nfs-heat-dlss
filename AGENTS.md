# AGENTS.md: NFS Heat DLSS

Operating notes for AI agents that install, troubleshoot, review or develop this project. Humans: start at
[README.md](README.md).

## Get the v0.1.1-alt-tab.1 build

Use the [v0.1.1-alt-tab.1 prerelease](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/tag/v0.1.1-alt-tab.1). GitHub’s latest stable release endpoint skips prereleases.
Download [`NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip`](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/download/v0.1.1-alt-tab.1/NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip) and [its checksum](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/download/v0.1.1-alt-tab.1/NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip.sha256).
In PowerShell, compare `(Get-FileHash .\NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip -Algorithm SHA256).Hash` with the first field
of the checksum file, ignoring case. Stop on mismatch. Extract outside the game folder, open `NFS-Heat-DLSS\`
and check that `manifest.json` reports `0.1.1-alt-tab.1`. Run the following commands there in Windows PowerShell 5.1 or PowerShell 7.

Use the named release ZIP for the compiled ASI files. For an existing installation, follow [Update or roll back](#update-or-roll-back) first.

## What this is

A mod for **Need for Speed Heat** (PC, Steam app 1222680, also sold on the EA app; Frostbite, DirectX 11 only) that
replaces the game's TAA with **NVIDIA DLAA** fed by the game's own depth, motion vectors and camera jitter, and can
run **DLSS 5 Neural Rendering** (NR) on the tone-mapped image before the HUD is composited.

- One ASI plugin (`bin/HeatDlssBridge.asi` or `bin/HeatDlssBridgeFinal.asi`) loaded by Ultimate ASI Loader as
  `d3d11.dll`. It calls NGX through OptiScaler-NR, which sits in the game folder as `dxgi.dll`.
- Single-player only. The game has no kernel anti-cheat, but online play with injected DLLs is untested: uninstall
  before going online.
- Status: experimental, v0.1.1-alt-tab.1. Offline tests only for this build. The original v0.1.0 was tested on one PC with Windows 11, RTX 4080 Super, 2560x1440, Steam build 1.0.60.7040.

## Facts an installer needs

| Item | Value |
|---|---|
| Game executable | `NeedForSpeedHeat.exe`, build 1.0.60.7040 (final patch) |
| Game folder (Steam default) | `C:\Program Files (x86)\Steam\steamapps\common\Need for Speed Heat` |
| Game settings file | `Documents\Need for Speed Heat\settings\PROFILEOPTIONS_profile` |
| Required settings | `GstRender.AntiAliasingPost 2` (TAA), `GstRender.ResolutionScale 1.000000`; the installer sets both |
| GPU | NVIDIA RTX (any generation) |
| NR runtime | `nvngx_dlssnr.dll` 310.9.16, supplied by the user. RTX 50: NVIDIA's signed DLL (SHA-256 `2BC19BC0…`). RTX 20/30/40: the openNR `compat-fp16-310.9.16` build of it (SHA-256 `CDFA6C1E…`). Never download one from an unofficial mirror on the user's behalf; ask the user for the file. |
| Downloaded by the installer | Ultimate ASI Loader 10.0.5, OptiScaler-NR 0.8.93 (jlrouzies-fr), NVIDIA `nvngx_dlss.dll` 310.9.16 from NVIDIA/DLSS; all pinned by SHA-256 in `manifest.json` |
| Files written to the game folder | `d3d11.dll`, `dxgi.dll`, `OptiScaler\`, `OptiScaler.ini`, `nvngx_dlss.dll`, `nvngx_dlssnr.dll` (with NR), `HeatDlssBridge.asi`, `HeatDlssBridge.install.json` (install record), `HeatDlssBridge.profile.backup` (if settings changed) |

## Install procedure

1. Preflight. Stop and report to the user if any check fails.
   - The game is not running: `Get-Process NeedForSpeedHeat -ErrorAction SilentlyContinue` returns nothing.
   - `.\heat-dlss.ps1 status` finds the game. If it does not, ask the user for the folder that contains
     `NeedForSpeedHeat.exe` and pass `-GamePath`.
   - None of the files in the table above already exist in the game folder. If they do, another mod (ReShade,
     another OptiScaler, an older copy of this bridge) owns them. Ask the user before removing anything.
2. Ask the user whether they want Neural Rendering. If yes, ask for the path to their `nvngx_dlssnr.dll`.
3. Install:
   - DLAA only: `.\heat-dlss.ps1 install`
   - DLAA + NR: `.\heat-dlss.ps1 install -NrDll "<path>"`
   The installer prints the result. A warning about the NR DLL hash or signature is informational; relay it.
4. Verify (needs the user to launch the game and drive for ~30 s, or launch it yourself if you can):
   - `heat-shader-probe-<pid>.log` in the game folder contains `DISPLAY_EVALUATE pred_ok=` lines whose `pred_ok`
     keeps growing. In final mode the same lines end with `TONEMAP_DLSS count=… uiUntouched=1`.
   - With NR: `OptiScaler.log` contains `DLSS-NR elapsed: … ms` lines.
   - No line contains `_FAIL` (`SHADOW_FAIL`, `DISPLAY_FAIL`, `TONEMAP_DLSS_FAIL`, `FINAL_SR_FAIL`).
   - F10 in game switches between DLSS and the game's TAA; each press logs `AB_TOGGLE F10 showDlss=0|1`.

## Update or roll back

Check `.\heat-dlss.ps1 status` first. If the requested version is already present, verify it in place.
If the NR DLL is missing, `nr-on` alone cannot add it. Reinstall with `-NrDll` if requested.
For a version change or reinstall, confirm removal with the user, close the game and follow [Update or remove](README.md#update-or-remove).
Keep the previous package and settings for rollback. Stop on unexpected leftovers. After reinstalling,
check the version with `status` and repeat the in-game checks above. Report any checks still pending.

## Operate

| Goal | Command (game closed unless noted) |
|---|---|
| Show state | `.\heat-dlss.ps1 status` |
| DLAA only, fastest | `.\heat-dlss.ps1 mode-taa` then `.\heat-dlss.ps1 nr-off` |
| DLSS + NR after tonemap (NR DLL already installed) | `.\heat-dlss.ps1 mode-final` then `.\heat-dlss.ps1 nr-on` |
| NR on/off live (game running) | edit `[DlssNr] Enabled=true|false` in `OptiScaler.ini`; OptiScaler-NR rereads it within ~200 ms |
| Remove everything | `.\heat-dlss.ps1 uninstall` (restores the two game settings) |

## Troubleshooting

| Symptom | Likely cause | What to do |
|---|---|---|
| Installer: "already in the game folder and belong to another mod" | ReShade / OptiScaler / older bridge files present | List them to the user; remove only with consent, then rerun |
| Game starts, no `heat-shader-probe-*.log` | ASI loader not loaded (wrong folder, `d3d11.dll` missing or replaced) | Check `d3d11.dll` hash against `manifest.json` |
| Log has no `DISPLAY_EVALUATE` | In-game AA is not TAA, or resolution scale is not 100% | Fix `PROFILEOPTIONS_profile` or the in-game menu |
| `pred_fail` grows quickly | Different game build (jitter sequence changed) | Report the build; the stalling fallback keeps it working but slower |
| NR has no effect, no `DLSS-NR elapsed` lines | Wrong or missing `nvngx_dlssnr.dll`, or signed DLL on RTX 20/30/40 | Ask the user for the openNR build or the signed DLL on RTX 50 |
| Black or frozen image | NGX failure | Collect `OptiScaler.log` and the probe log; uninstall to restore the game |

## Safety rules for agents

- Do not overwrite or delete files you did not install. `HeatDlssBridge.install.json` lists what this mod owns.
- Do not redistribute NVIDIA DLLs, and do not fetch `nvngx_dlssnr.dll` from third-party hosts without the user's
  explicit choice.
- Do not change the user's Frosty mod packs or Steam launch options; this mod does not need them.
- Close the game before install, uninstall or mode changes.

## Repository map

| Path | Purpose |
|---|---|
| `src/native-probe/heat_d3d11_probe.cpp` | D3D11 hooks (MinHook), shader hashing, TAA/tonemap pass detection, A/B toggle |
| `src/native-probe/HeatShadowBackend.h` | NGX evaluation, compute-state save/restore, jitter prediction (Halton ring), display copy |
| `src/native-probe/HeatFinalUpscale.h` | Final mode: raw copy at TAA, DLSS + NR right after the tonemap draw |
| `src/native-probe/bridge-dlaa.cpp`, `bridge-final.cpp` | Build entry points (feature defines) for the two variants |
| `heat-dlss.ps1` | Installer and mode switcher; reads `manifest.json` |
| `manifest.json` | Pinned download URLs and SHA-256, payload hashes, OptiScaler.ini keys, required game settings |
| `extras/HeatDlssBridge-NR-keys.ahk` | Optional AutoHotkey v2 live NR presets |
| `build.cmd`, `tools/Get-NgxHeaders.ps1` | Build; NGX headers are downloaded, not vendored |

Shader hashes the bridge matches: TAA compute `7c20edc9…`, tonemap pixel shader `6a05f85f…`
(`heat_d3d11_probe.cpp`). A game patch that changes them stops the bridge from engaging.

## Issues and contributions

Follow [Issues and contributions](README.md#issues-and-contributions). Check both open and closed issues
and [pull requests](https://github.com/TheWeaklessOne/nfs-heat-dlss/pulls?q=is%3Apr) first. Reproduce the problem where possible.
Keep logs private until redacted. Submit only when the user requests it.

## Develop and release

- After building, run `tests\resize-warp.cmd` for the offline resize test. It uses D3D11 WARP and stubs NGX
  release. For issue #1, also check fullscreen Alt+Tab while driving with DLAA on and off in both modes.
  Look for `TAA_PAUSE` and `TAA_RESUME` if inputs changed, then verify F10 and the rendered image.
- Build: `build.cmd` (VS 2022+ C++ x64). Outputs `bin\HeatDlssBridge.asi` and `bin\HeatDlssBridgeFinal.asi`.
- After changing a dependency, update its URL and SHA-256 in `manifest.json`, then test install and uninstall on a
  scratch folder (`-GamePath <dir with an empty NeedForSpeedHeat.exe> -ProfilePath <copy of the settings file>`).
- Release: bump `manifest.json` `version` and the payload hashes, zip `bin`, `extras`, `licenses`, `heat-dlss.ps1`,
  `manifest.json`, `INSTALL.cmd`, `UNINSTALL.cmd`, `LICENSE`, `README.md`, `AGENTS.md`, and attach it with a
  `.sha256` file to a GitHub release. Mirror on Nexus Mods
  ([mod 833](https://www.nexusmods.com/needforspeedheat/mods/833)) with the AI-Generated tag.
- Before tagging, check that the commit contains the guide, the manifest version matches the tag and all
  download links name the intended release assets. Package the docs from that commit. Check the ZIP contents,
  checksum and install steps against the published assets. Link the matching guide in the release notes.
- Commits use the GitHub noreply address. Upstream history (widmonstertony/nfs-heat-fsr4-xefg, MIT) is kept for
  attribution.
