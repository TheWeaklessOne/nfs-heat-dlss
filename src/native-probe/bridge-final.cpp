// NFS Heat "final" mode: game TAA bypassed; DLSS (+ OptiScaler DLSS 5 NR) runs on the finished, tone-mapped and
// colour-graded picture at the game's final copy pass, BEFORE the UI is drawn on top (HUD untouched).
// Based on widmonstertony/nfs-heat-fsr4-xefg HEAT_FINAL_SR (MIT), without XeFG.
#define HEAT_PUBLIC_BUILD
#define HEAT_PLAY_SESSION
#define HEAT_BACKEND_FRAME_LIMIT 0xffffffffu
#define HEAT_DRIVING_TAA
#define HEAT_FINAL_SR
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
