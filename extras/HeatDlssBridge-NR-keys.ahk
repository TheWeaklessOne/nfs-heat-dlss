#Requires AutoHotkey v2.0
#SingleInstance Force
; Live DLSS 5 Neural Rendering presets for the NFS Heat DLSS bridge.
; OptiScaler-NR re-reads [DlssNr] from OptiScaler.ini while the game runs (about 200 ms).
; Put this file in the game folder (next to OptiScaler.ini) and start it after the game.
; Keys work only while the game window is in front:
;   F4  NR on/off            F5  Natural x1 (default)   F6  Natural x2
;   F7  Cinematic x2 strong  F8  Max x3
;   F10 is the bridge's own A/B switch (DLSS vs the game's TAA).
; Exits by itself a few seconds after the game closes.
Ini := A_ScriptDir "\OptiScaler.ini"
Sec := "DlssNr"
if !FileExist(Ini) {
    MsgBox("OptiScaler.ini not found next to this script:`n" Ini)
    ExitApp()
}

Presets := Map(
    "F5", ["Natural x1", Map("Passes", "1", "Style", "1", "Preset", "auto", "Intensity", "1.0", "LocalStructure", "auto", "LocalTone", "auto")],
    "F6", ["Natural x2", Map("Passes", "2", "Style", "1", "Preset", "auto", "Intensity", "1.0", "LocalStructure", "auto", "LocalTone", "auto")],
    "F7", ["Cinematic x2 strong", Map("Passes", "2", "Style", "2", "Preset", "auto", "Intensity", "1.3", "LocalStructure", "1.2", "LocalTone", "1.1")],
    "F8", ["Max x3", Map("Passes", "3", "Style", "2", "Preset", "auto", "Intensity", "1.5", "LocalStructure", "1.4", "LocalTone", "1.2")]
)

Tip(text) {
    ToolTip("NR: " text, 40, 40)
    SetTimer(() => ToolTip(), -2500)
}

ApplyPreset(key) {
    global Ini, Sec, Presets
    p := Presets[key]
    for k, v in p[2]
        IniWrite(v, Ini, Sec, k)
    IniWrite("true", Ini, Sec, "Enabled")
    Tip(p[1])
}

#HotIf WinActive("ahk_exe NeedForSpeedHeat.exe")
F4:: {
    global Ini, Sec
    v := IniRead(Ini, Sec, "Enabled", "false") = "true" ? "false" : "true"
    IniWrite(v, Ini, Sec, "Enabled")
    Tip(v = "true" ? "ON" : "OFF")
}
F5::ApplyPreset("F5")
F6::ApplyPreset("F6")
F7::ApplyPreset("F7")
F8::ApplyPreset("F8")
#HotIf

SetTimer(() => ProcessExist("NeedForSpeedHeat.exe") ? 0 : ExitApp(), 5000)
