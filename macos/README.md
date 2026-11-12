# Apple silicon route investigation

This directory is **not a macOS installer**. The existing Windows/5600M release, manifest and installer are unchanged.

For the owner's Apple M5 Max, the preferred adaptation target is native MetalFX temporal upscaling followed by native MetalFX 2× frame interpolation. Reuse Heat's verified main-color/depth/motion/camera extraction rather than treating the Windows Navi12 FSR runtime as an Apple GPU backend. This preference is based on the available native APIs and avoiding the additional Windows DX11/DX12 path; it is **not a measured claim that this combination is fastest or free of ghosting**.

## Evidence on 2026-11-12

- `query-metalfx.m` reports `Apple M5 Max`, spatial support `1`, temporal support `1`, frame-interpolation support `1` on macOS 27.3. This queries the actual device. It does not encode interpolated frames.
- `probe-dx11.c`, using the installed Highball Wine 11 r28 and DXMT in a separate test prefix, clears/copies/reads back 2,048 pixels with zero errors. `ID3D11Device1` and the bridge's `CreateDeviceContextState` call succeed. See `dxmt-prerequisites.txt`.
- Those checks do **not** validate game motion vectors, temporal upscaling, shared-resource synchronization, interpolation, pacing or fullscreen transitions.
- A separate mixed DXMT/D3DMetal interop probe did not return from D3D12 device creation with the DXMT adapter. This is an unresolved integration failure, not proof that every cross-API path or the hardware is unsupported. `probe-interop.c` retains the small reproduction. No API success, texture sharing or GPU output is claimed for that test.
- Local matching-runtime audit: the installed XeFG, XeLL and FidelityFX loader in Wukong do not match this release's Windows manifest; the pinned OptiScaler and Navi12 upscaler were not found. Those files were only hashed, not copied, modified or installed into Heat.

## Required integration work

1. Feed the captured Heat resources into DXMT's native MetalFX temporal path, with validated jitter, reversed-depth and motion-vector conventions. DXMT already exports the D3D11 NGX temporal-upscale interface; that does not itself provide frame generation.
2. Add the native interpolation handoff with resource lifetime and producer/consumer synchronization. Querying `supportsDevice` is not this handoff.
3. Present real and generated frames at the correct times, preserve game UI, reset histories on loading/menu/resize, and verify both real/presented frame counts and motion artifacts in game.

Keep native Steam, the common EA container, native output size, audio and caches. Do not install the Windows-only manifest by skipping its hardware checks or label the running game as MetalFX temporal/2× before dispatch and presentation are demonstrated. No game DLLs or settings were changed for this investigation.

Build the authored probes with an existing MinGW compiler (`-ld3d11 -ldxgi -ldxguid`; interop also needs `-ld3d12`). Run them only in an isolated test prefix with the intended renderer paths. Build the capability query with `xcrun clang -fobjc-arc query-metalfx.m -framework Foundation -framework Metal -framework MetalFX`.

Primary references: [DXMT NGX implementation](https://github.com/3Shain/dxmt/blob/main/src/nvngx/nvngx.cpp), [Apple MetalFX temporal scaler](https://developer.apple.com/documentation/metalfx/mtlfxtemporalscaler), [Apple MetalFX frame interpolator](https://developer.apple.com/documentation/metalfx/mtlfxframeinterpolator).
