# Qt Script Generator for Qt 6

Ports the Qt Labs Qt Script Generator to Qt 6. It generates QtScript binding
plugins from Qt headers and typesystem XML, and includes `qs_eval` to run
scripts. The Qt 5 multimedia, OpenGL and XML Patterns bindings are not included.

Tested on Windows with MSVC (Release), Qt 6.8.3 and 6.12.1. QtScript is not part
of Qt 6: build and install the separate
[QtScript Qt 6 port](https://github.com/JulienMaille/qtscript-qt6) first.

Plugins: `qt.core`, `qt.gui`, `qt.widgets`, `qt.network`, `qt.sql`, `qt.xml`,
`qt.printsupport`, `qt.uitools`, `qt.svg`.

## Requirements

Windows x64, MSVC, PowerShell, CMake 3.25+, Ninja, qmake and nmake; a Qt 6.8.3 or
6.12.1 prefix with the modules in `CMakeLists.txt`; and QtScript plus
QtScriptTools installed from the port above.

## Quick start

```powershell
$Qt = 'C:\Qt\6.12.1\msvc2022_64'   # or C:\Qt\6.8.3\msvc2022_64
$QtScript = $Qt                     # change if QtScript is in another prefix

.\generator\build-generator.ps1 -QtPrefix $Qt -Configuration Release
.\generator\regen-all.ps1 -QtPrefix $Qt -ApplyCurated -PublishRoot $PWD.Path
.\build.ps1 -QtPrefix $Qt -QtScriptPrefix $QtScript -Configuration Release
.\test.ps1 -QtPrefix $Qt -QtScriptPrefix $QtScript -Configuration Release
```

`regen-all.ps1` cleans `regen-test/` and replaces `generated_cpp/`; generated
sources are not tracked, so rerun it after changing the generator, typesystems,
curated sources or Qt version. Outputs: `plugins/script/*.dll` and
`qtbindings/qs_eval/release/qs_eval.exe`.

## Run a script

```powershell
$env:PATH = "$QtScript\bin;$Qt\bin;$env:PATH"
.\qtbindings\qs_eval\release\qs_eval.exe .\examples\CollidingMice.js
```

Run with no script (or `-i`) for an interactive prompt. For headless runs, set
`$env:QT_QPA_PLATFORM = 'offscreen'`.

## Using the generator

`generator/release/generator.exe` takes a header file and a typesystem file:

```text
generator [options] header-file typesystem-file
```

See `generator.exe --help` for options (`--output-directory=`, `--include-paths=`,
`--debug-level=`, `--no-suppress-warnings`, `--print-stdout`). To generate one
module, run inside `generator/` so relative paths in `build_<module>.txt` resolve:

```powershell
$env:QTDIR = $Qt
$env:PATH = "$Qt\bin;$env:PATH"

Push-Location generator
.\release\generator.exe qtscript_masterinclude_qt6.h build_core.txt `
  --output-directory="$env:TEMP\qtcore-gen"
Pop-Location
```

This writes `generated_cpp\com_trolltech_qt_core\` (plus `doc\` and `jsx\`). For
a custom module, add its typesystem XML and a `build_<name>.txt` entry using
`<load-typesystem>`, then build the generated `.pri` project in your own plugin.

`regen-all.ps1` runs all nine modules and accepts `-Modules`, `-OutputRoot`,
`-NoClean`, `-ApplyCurated` and `-PublishRoot` (use `-ApplyCurated` for this
repository's bindings). Rejection logs under
`<OutputRoot>\logs\<module>\mjb_rejected_*.log` list skipped members and reasons.
Edit generator sources, `generator/typesystem_*.xml`,
`generator/qtscript_masterinclude_qt6.h` or `generator/curated/`; never edit
`generated_cpp/`, which is ignored and overwritten on regeneration.

## Checks

`test.ps1` runs the smoke suites plus surface-coverage, enum-value and
construction checks; `-Skip*` switches are for quick local runs only.

```powershell
.\tools\surface-contract.ps1 -GeneratedRoot .\generated_cpp
.\tools\reject-budget.ps1 -LogRoot .\regen-test\logs
```

For Qt 6.8.3 pass `-Contract .\generator\surface-contract-qt683.json`. Update
contracts and the budget with `-Update` after reviewing a regeneration (`-Force`
only for an intentional contract loss). CI runs these checks on both Qt lines.

## License

See `LICENSE.LGPL`, `LGPL_EXCEPTION.txt` and `LICENSE.PREVIEW.COMMERCIAL`.
