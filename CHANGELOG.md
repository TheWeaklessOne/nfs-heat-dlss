# Release notes

## v0.1.1-alt-tab.1 (prerelease)

- Both DLAA modes now fall back to the game's TAA while render textures change size. Once the inputs match again for three consecutive TAA passes, the bridge resets temporal history and rebuilds resources if needed. F10 keeps your last selection. Thanks to @interchxnge for [reporting the fullscreen Alt+Tab issue](https://github.com/TheWeaklessOne/nfs-heat-dlss/issues/1) and checking that borderless mode was unaffected.
