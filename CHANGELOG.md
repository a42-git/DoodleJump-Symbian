# Changelog

## 1.0.0
- Standalone project with all imported resources, raster icon and portable build helpers.
- Persistent opt-in Debug mode; diagnostics hidden and persistent logging disabled by default.
- New log filename `DoodleJump.log`, simplified diagnostics, removed menu paint-rate logging.
- Retains RC 04 gameplay, rendering, audio, continuous game-over presentation and foreground handling.
- Host regression checks passed; final native build and device verification pending.

## RC 04 (validated baseline)
- Continuous scrolling game-over transition with tilt control.
- Automatic gameplay pause on backgrounding and locking; proper resume.
- Same SIS tested successfully on Nokia 808 PureView and Nokia N8 by the project developer.
- 1024-byte DevSound audio submissions, offline texture atlas/background, consolidated PCM bank, raster icon.
