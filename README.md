# LOST CHORUS
A JUCE-based stereo chorus VST3 for Windows, with a pedal-inspired interface.

Independent project by Lost Generation Audio. Not affiliated with or endorsed by Electro-Harmonix. This recreates a general chorus effect concept and does not use proprietary Small Clone code, artwork or branding.

## Controls
- RATE: LFO speed, 0.05–8 Hz.
- DEPTH: modulation depth.
- MIX: dry/wet balance.
- BYPASS: effect bypass.

## Build on Windows
1. Install Visual Studio 2022 with Desktop development with C++, CMake 3.22+ and Git.
2. In PowerShell at the repository root:
   ```powershell
   cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release --target LOST_CHORUS_VST3
   ```
3. Find the VST3 bundle under build/LOST_CHORUS_artefacts/Release/VST3 and copy it to the system VST3 folder. Rescan plugins in FL Studio.

GitHub Actions builds a Windows x64 VST3 on pushes to main. Download the ZIP from a successful workflow run's Artifacts section.

Supports mono/stereo, host automation and saved parameter state. The binary is not included until the Windows workflow succeeds.
