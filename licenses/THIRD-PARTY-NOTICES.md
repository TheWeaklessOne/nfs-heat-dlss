# Third-party notices

The compiled bridge (`bin\*.asi`) contains MinHook; its notice is in `MinHook.txt`.

This repository and its release zip contain no other third-party binaries. `heat-dlss.ps1 install` downloads these
files from their authors' GitHub releases, checks each one against the SHA-256 pinned in `manifest.json`, and copies
them into the game folder:

| File in the game folder | Project | License |
|---|---|---|
| `d3d11.dll` | [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) v10.0.5 by ThirteenAG | MIT (`Ultimate-ASI-Loader.txt`) |
| `dxgi.dll`, `OptiScaler\`, `OptiScaler.ini` | [OptiScaler-DLSSNR-PreSR-Multipass](https://github.com/jlrouzies-fr/OptiScaler-DLSSNR-PreSR-Multipass) v0.8.93 (jlrouzies-fr), a fork of [wilsjo2's](https://github.com/wilsjo2/OptiScaler-DLSSNR-PreSR-Multipass) and [Dagherbou's](https://github.com/Dagherbou/OptiScaler_DLSSNR) DLSS-NR builds of [OptiScaler](https://github.com/optiscaler/OptiScaler) | GPL-3.0; bundled Intel XeSS and AMD FidelityFX files under their own licenses (see `OptiScaler\` and the release zip) |
| `nvngx_dlss.dll` | [NVIDIA DLSS SDK](https://github.com/NVIDIA/DLSS) v310.9.16, unmodified and signed by NVIDIA | [NVIDIA RTX SDKs license](https://github.com/NVIDIA/DLSS/blob/main/LICENSE.txt) |

`nvngx_dlssnr.dll` (DLSS 5 Neural Rendering) is neither shipped nor downloaded. The user supplies it.

The NVIDIA NGX headers are a build-time dependency: `build.cmd` downloads them from NVIDIA/DLSS. They are not
vendored here.

No game files, game shader bytecode or drivers are distributed. The bridge recognises the game's shaders by hash only.

None of these authors, NVIDIA or Electronic Arts endorse this project.
