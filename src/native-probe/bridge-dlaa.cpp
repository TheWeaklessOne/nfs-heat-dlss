// NFS Heat TAA -> DLSS (DLAA) bridge, NVIDIA build. Based on widmonstertony/nfs-heat-fsr4-xefg (MIT).
// Replaces the game's main-colour TAA output with DLSS evaluated on the same pre-TAA inputs
// (jittered HDR colour, depth, motion vectors, camera jitter). Post-processing and UI stay the game's.
// NGX provider = OptiScaler(-NR) as dxgi.dll (Dx11Upscaler=dlss_12 for DLSS + Neural Rendering).
#define HEAT_PUBLIC_BUILD
#define HEAT_PLAY_SESSION
#define HEAT_BACKEND_FRAME_LIMIT 0xffffffffu
#define HEAT_DRIVING_TAA
#define HEAT_FG_ARMED_TEST
#define HEAT_FG_NO_STATE_SWAP
#define HEAT_FG_EXPLICIT_COMPUTE_STATE
#define HEAT_DISPLAY_TEST
#define HEAT_SHADOW_LONG
#define HEAT_SHADOW_DELAYED
#define HEAT_SHADOW_BACKEND
#define HEAT_SHADER_CAPTURE_V5
#define HEAT_SHADER_CAPTURE_V4
#define HEAT_SHADER_CAPTURE
#include "heat_d3d11_probe.cpp"
