anyClick
========

Local-network app to share keyboard and mouse between Windows and macOS. This is a starter skeleton to get the project building on both platforms. More modules will be added iteratively (protocol, networking, input capture/inject, UI, etc.).

Build (macOS)
-------------
```bash
./scripts/build_macos.sh
```

Build (Windows)
---------------
From a Developer Command Prompt:
```bat
scripts\\build_windows.bat
```

Manual build (any platform)
---------------------------
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Roadmap
-------
See `plan.md` for architecture, modules, and milestones.


