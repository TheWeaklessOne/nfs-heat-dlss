# NFS Heat DLSS

This mod replaces TAA in Need for Speed Heat with NVIDIA DLAA using the game’s depth and motion vectors.
DLSS 5 Neural Rendering is optional. **Experimental · Windows · RTX · single-player only.**

**Fullscreen Alt+Tab test build.** Both modes passed offline tests with simulated NGX calls. In-game verification is pending. [Upgrading from v0.1.0?](#update-or-remove)

**Ask your agent**

```text
Install NFS Heat DLSS v0.1.1-alt-tab.1. Check compatibility, ask before removing an existing install, verify and show how to uninstall. Use https://github.com/TheWeaklessOne/nfs-heat-dlss/blob/v0.1.1-alt-tab.1/AGENTS.md
```

**[Install manually](#install)** — Close the game, extract the [v0.1.1-alt-tab.1 ZIP](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/download/v0.1.1-alt-tab.1/NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip) outside the game folder and run `INSTALL.cmd`.
Press **F10** while driving to compare DLAA with TAA.

**[Agent guide](AGENTS.md)** · [Requirements](#requirements) · [Update or remove](#update-or-remove) · [Report a bug](#issues-and-contributions)

Also on Nexus Mods: [Heat DLSS](https://www.nexusmods.com/needforspeedheat/mods/833).

## Screenshots

Same frame, switched live with F10 (DLSS vs the game's TAA) and the NR toggle. 2560x1440, crops enlarged 2x.
The HUD is identical in all three: it never goes through DLSS or the neural model.

![Night in Palm City: towers and billboard](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-city-zoom1.png)
![Night in Palm City: street lights and foliage](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-city-zoom2.png)
![Night in Palm City: wet asphalt and the car](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-city-zoom3.png)
![Night, neon sign](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-night-zoom-sign.png)
![Night, chain-link fence and puddle](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-night-zoom-fence.png)
![Day, radio tower: TAA loses the antenna, DLAA keeps it](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-zoom-tower.png)
![Day, palms over the bay](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-zoom-palms.png)

Full frames: Palm City [TAA](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-city-taa.jpg) / [DLAA](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-city-dlaa.jpg) /
[DLAA + NR](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-city-nr.jpg), garage at night [TAA](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-night-taa.jpg) / [DLAA](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-night-dlaa.jpg) /
[DLAA + NR](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-night-nr.jpg), day [TAA](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-day-taa.jpg) / [DLAA](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-day-dlaa.jpg) /
[DLAA + NR](https://raw.githubusercontent.com/TheWeaklessOne/nfs-heat-dlss/v0.1.1-alt-tab.1/docs/img/heat-day-nr.jpg).

What to look for: DLAA resolves thin geometry the game's TAA blurs away (antenna, tower lattice, power lines, the
fence mesh) and keeps foliage crisp. NR makes neon and lamps punchier and lifts night shadows; by day it slightly
mutes the colour.

## Modes

| Mode | What happens | Measured at 1440p |
|---|---|---|
| `taa` | DLAA (preset K) replaces the output of the game's TAA. Bloom, depth of field, motion blur, tonemapping and the UI are still the game's. | 139 fps vs 151 fps with the game's TAA; temporal flicker on a static scene down 58% |
| `final` | The game's TAA is bypassed. Right after the tonemap pass, DLSS and then DLSS 5 Neural Rendering (through OptiScaler-NR) run on the finished, colour-graded image and the result is written back. Heat draws its UI into a separate target and composites it afterwards, so the HUD stays out of the model. | NR costs about 4 ms of GPU time per pass; "Natural x2" (two passes) ran at 69 fps, 1% low 52 |

The installer picks `final` when you give it an NR runtime and `taa` otherwise. You can switch at any time with the
game closed.

## Requirements

- Need for Speed Heat for PC, build 1.0.60.7040 (the final patch; Steam and EA app share it, but only the Steam
  copy was tested).
- An NVIDIA RTX GPU and a recent driver.
- For Neural Rendering only: `nvngx_dlssnr.dll` 310.9.16. This project does not ship or download it.
  - RTX 50: NVIDIA's signed DLL, as shipped by games with DLSS 5 support.
  - RTX 20/30/40: the signed DLL only runs on RTX 50. Build the compatibility DLL from it with
    [openNR](https://github.com/clshortfuse/openNR) (profile `compat-fp16-310.9.16`). Its output (SHA-256 `CDFA6C1E…`)
    is the one this mod was tested with on an RTX 4080 Super.

## Install

If Heat already has this mod, [remove the installed version](#update-or-remove) before installing the test build.

1. Download [`NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip`](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/download/v0.1.1-alt-tab.1/NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip) from the [v0.1.1-alt-tab.1 prerelease](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/tag/v0.1.1-alt-tab.1).
   Check its [SHA-256](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/download/v0.1.1-alt-tab.1/NFS-Heat-DLSS-v0.1.1-alt-tab.1.zip.sha256) before extracting outside the game folder. GitHub’s source archives omit the built mod.
2. Close the game.
3. Run `INSTALL.cmd`. To enable Neural Rendering, use PowerShell instead:

   ```powershell
   .\heat-dlss.ps1 install -NrDll "C:\path\to\nvngx_dlssnr.dll"
   ```

The installer finds the game through Steam or the EA app registry entry (or takes `-GamePath`). It downloads
Ultimate ASI Loader, OptiScaler-NR and NVIDIA's `nvngx_dlss.dll` from their GitHub releases and checks each one
against the SHA-256 pinned in `manifest.json`. It stops if any of its files (`d3d11.dll`, `dxgi.dll`,
`OptiScaler.ini` and so on) is already in the game folder, so it never overwrites another mod.

The bridge needs the in-game TAA at a 100% resolution scale. The installer sets `AntiAliasingPost` and
`ResolutionScale` in `Documents\Need for Speed Heat\settings\PROFILEOPTIONS_profile` and restores them on uninstall.
Keep it that way in the graphics menu.

Frosty mods can stay. Testing was done with a Frosty pack that includes "Sharpening and Film Grain Begone". The two
shaders the bridge looks for (TAA and tonemap) have the same hashes upstream found on its own setup, so they do not
seem to depend on post-FX mods. A completely unmodded game was not tested.

## Update or remove

Keep each extracted folder for removal or rollback to [v0.1.0](https://github.com/TheWeaklessOne/nfs-heat-dlss/releases/tag/v0.1.0).
Close the game. Back up your edited `OptiScaler.ini` and any custom files in `OptiScaler\`.
Run `UNINSTALL.cmd` from the installed version’s folder to restore the saved anti-aliasing and resolution scale. Check any warnings about files left behind.
For an update or rollback, extract the desired version into a fresh folder and follow its own install guide.
Reapply custom settings selectively. Run `.\heat-dlss.ps1 status` in PowerShell to check the installed version.

## Use

| Command | Effect |
|---|---|
| `.\heat-dlss.ps1 status` | Shows where it is installed, the mode and the NR state |
| `.\heat-dlss.ps1 mode-final` / `mode-taa` | Switches the bridge variant (game closed) |
| `.\heat-dlss.ps1 nr-on` / `nr-off` | Neural Rendering on or off; takes effect on the next start |
| `UNINSTALL.cmd` | Removes exactly the files the installer wrote and restores the two game settings |

In game:

- **F10**: A/B switch between DLSS and the game's own TAA. In `taa` mode DLSS keeps running while you view TAA.
- **F9**: turns the bridge off until the next start.
- A file named `HeatDlssBridge.off` next to the ASI does the same as F10 (useful for scripted captures).

Live NR presets: copy `extras\HeatDlssBridge-NR-keys.ahk` into the game folder and run it with
[AutoHotkey v2](https://www.autohotkey.com/) after the game starts. F4 toggles NR. F5 to F8 switch between Natural
x1 (the default), Natural x2, Cinematic x2 strong and Max x3. OptiScaler-NR rereads these settings from
`OptiScaler.ini` within about 200 ms, so no restart is needed.

**Online play:** run `UNINSTALL.cmd` first. The mod has not been tested online.

## How it works

- Ultimate ASI Loader (as `d3d11.dll`) loads `HeatDlssBridge.asi`. The ASI hooks `ID3D11DeviceContext::Dispatch`
  and identifies the main-colour TAA compute shader by SHA-256. The garage and menu TAA uses a different shader and is
  left alone.
- At that dispatch: `t0` is depth (reversed Z), `t1` is low-resolution motion vectors (NDC, scaled −0.5·width and
  +0.5·height), `t3` is the jittered HDR colour (R11G11B10F), and `CB0` (512 bytes) holds size, inverse
  view-projection, frame time, the reset flag and exposure.
- DLSS is evaluated through the NGX API exported by OptiScaler-NR (`dxgi.dll` in the game folder): DLAA with the HDR,
  auto-exposure, inverted-depth and low-resolution-MV flags, sharpness 0, preset K.
- `taa` mode copies the DLSS result over the TAA output UAV after the game's own dispatch. The TAA history buffer is
  never touched.
- `final` mode copies the raw jittered colour into the TAA output and, right after the tonemap draw (target 2560x1440
  R10G10B10A2), runs DLSS plus NR on that image with the depth, motion vectors and jitter captured at the TAA pass.

**Jitter without a GPU stall.** Reading `CB0` every frame through a staging copy and a blocking `Map` cost 30% of the
frame rate (107 vs 151 fps). The game's jitter turned out to be exactly `X = 0.5 − Halton2(k)`,
`Y = frac(Halton3(k) + 1/6) − 0.5`, with `k` advancing once per frame (fit error around 1e-5 over 250 frames).
The bridge copies `CB0` into a 4-deep staging ring, reads the copy from three passes earlier with
`D3D11_MAP_FLAG_DO_NOT_WAIT`, recovers `k` from that jitter and predicts the current one. Every prediction is checked
when its own constants arrive. An unknown or failed state falls back to the blocking read for that frame. In a field
test that gave 4455 verified predictions, 12 misses (during a world load) and 3 blocking reads per session.

## Known limits

- The reset flag, frame time and exposure come from constants three frames old, so a camera cut resets the DLSS
  history three frames late. No ghosting was seen in testing, but cutscenes were not checked.
- Shader hashes belong to build 1.0.60.7040.
- DLAA only. The render resolution has to equal the output resolution.
- Not tested: long sessions, rain while driving, the EA app copy, ultrawide or 4K, other GPUs.

## Original v0.1.0 test system

Windows 11, Ryzen 7 7800X3D, RTX 4080 Super, 2560x1440, borderless window, Ultra preset, Steam build 1.0.60.7040,
November 2026. Frame rates were recorded with PresentMon on a static daytime scene near the garage.

## Build

Run `build.cmd`. It needs Visual Studio 2022 or newer with the C++ x64 tools and a Windows SDK. It downloads the NGX
headers from NVIDIA/DLSS v310.9.16 into `build\` and writes `bin\HeatDlssBridge.asi` (`taa`) and
`bin\HeatDlssBridgeFinal.asi` (`final`). The installer accepts self-built binaries with a warning.

## Issues and contributions

[Search existing reports](https://github.com/TheWeaklessOne/nfs-heat-dlss/issues?q=is%3Aissue) before [opening an issue](https://github.com/TheWeaklessOne/nfs-heat-dlss/issues/new).
Include the mod version, game build and store, GPU and driver, rendering mode, steps to reproduce,
and what you expected and saw. Share only relevant lines from `heat-shader-probe-*.log` and `OptiScaler.log`.
Remove usernames and personal paths.

For a fix, fork the repo, branch from `main`, [build](#build) and follow the [test instructions](AGENTS.md#develop-and-release).
Open a focused PR against `main` with the issue link, what changed and what you tested. Distinguish scratch installs
from in-game tests. Leave game files and NVIDIA DLLs out of the PR.

## Credits

- [widmonstertony/nfs-heat-fsr4-xefg](https://github.com/widmonstertony/nfs-heat-fsr4-xefg) found the TAA pass, its
  inputs and the final-pass approach, and wrote the state guards this bridge is built on. This repository keeps its
  history. Changes here: the NVIDIA DLSS/DLAA display path without XeFG, explicit compute-state save and restore,
  auto-detection of the TAA output slot and format, recovery from restore mismatches, the A/B switch, stall-free
  jitter prediction, and running DLSS and NR after the tonemap pass.
- OptiScaler and its DLSS-NR forks by Dagherbou, wilsjo2 and jlrouzies-fr do the NGX side and Neural Rendering.
- ThirteenAG for Ultimate ASI Loader, Tsuda Kageyu for MinHook, clshortfuse for openNR.

The changes in this fork were written with AI coding agents (Claude Code), directed and tested in game by
TheWeaklessOne.

## License

MIT (see `LICENSE`). Third-party components keep their own licenses: see `licenses/THIRD-PARTY-NOTICES.md`.
