# Manual raster icon packaging (if Python is unavailable)

After qmake, in the generated application `DoodleJump.rss`, set `number_of_icons = 1;` and set `icon_file = "\\resource\\apps\\DoodleJump.mbm";` (the resource compiler requires doubled backslashes in the RSS string).

In `DoodleJump_template.pkg`, replace the generated MIF deployment line with a line containing the full path to the included MBM in **your** checkout:

```
"<checkout>/DoodleJump.mbm" - "!:\resource\apps\DoodleJump.mbm"
```

If `DoodleJump_stub.pkg` exists, replace its `DoodleJump.mif` destination with `DoodleJump.mbm`. Do not change the UID, other resource entries, or private asset destinations. Build and package without regenerating the project, then check the generated references again. The compiled app must still be tested on the phone. The normal recommended method is `patch_icon.py` with its SHA-256 verification of the bundled MBM.
