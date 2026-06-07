# FMOD SDK placement

Place the FMOD Core API files here so the Visual Studio project can build from
relative paths on another computer.

Expected layout:

```text
external/fmod/
  inc/
    fmod.hpp
    fmod_errors.h
    ...
  lib/
    x64/
      fmod_vc.lib
      fmod.dll
    x86/
      fmod_vc.lib
      fmod.dll
  bin/
    x64/
      fmod.dll
    x86/
      fmod.dll
```

The project uses:

- `$(ProjectDir)external\fmod\inc` for C/C++ includes
- `$(ProjectDir)external\fmod\lib\$(Platform)` for linker libraries
- `$(ProjectDir)external\fmod\bin\$(Platform)` for the runtime DLL, with
  `lib\$(Platform)` as a fallback because the FMOD Windows SDK often keeps the
  DLL next to the import library

For `Win32`, the project maps the platform folder to `x86`. For `x64`, it uses
`x64`.

After `fmod.dll` is present, the after-build copy target places it next to the
generated `.exe` automatically.
