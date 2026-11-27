# 1.0.0 verification

- Authoritative uploaded project `Beta02.zip` root main.cpp and alphamenu.h match the RC 04 patch byte for byte before release edits.
- Five C++98 regression executables compiled and passed: engine, aiming, mixer, scenario RNG ordering, audio queue. Engine reference: 11,170 ticks, 46 bounces, score 337.
- Game engine, scenario data, audio worker/mixer, offline rects and all imported assets are byte-identical to the uploaded RC 04 project.
- All QRC paths resolve to nonempty files; PNGs decode/verify; atlas 1024x1024, background 360x640.
- All 20 PCM bank entries match their individual samples byte for byte. MBM checksum matches the validated icon.
- Portable icon patch and asset verification passed against a fixture constructed from the supplied generated RSS/PKG files with MIF references restored. This is not a fresh SDK qmake run.
- Python helpers compile successfully.

Not verified: native Qt 4.7.4/GCCE build, new SIS creation/signing, debug setting persistence and UI on hardware, final release regression test. The developer reported full RC 04 hardware validation on both Nokia 808 and N8, before release-only modifications.
