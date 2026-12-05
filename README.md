# GHOST · Absence / D.A Production

Extract this ZIP into a GitHub repository. CMakeLists.txt and .github/workflows/build.yml belong at repository root. Push to start both builds, or use Actions → Build GHOST → Run workflow.

## Downloads after a successful run
Windows delivers Ghost-Absence-Windows-x64-VST3.zip containing GHOST.vst3. macOS delivers Ghost-Absence-macOS-Universal-AU.zip containing GHOST.component with arm64 and x86_64. The macOS build has an ad-hoc signature. Developer ID signing and notarization are separate distribution steps. Native-editor artifacts include screenshots of the actual editor after feeding it a test signal, at 640, 960 and 2304 px widths.

## Artwork
Design/approved-target.webp is the customer's comparison reference. Assets/ contains the original reconstructed panel, metal cap, socket, separate pointer, switch states, preset controls and lower-panel particle texture. Source/Editor.cpp uses these resources in JUCE. The two spectral plots read measurements from the DSP. Labels and values follow automation and current state. The first factory setting is Phantom Memory matching the supplied dial values. Save stores one user snapshot. The host can recall session parameters, but a frozen fragment is transient. Design/ holds the artboards, geometry, material sources and original design-stage notes. Current implementation and verification status is recorded here.

## Processing
1024-sample Hann analysis, 256-sample hop, per-bin magnitude capture with a soft attack and exponential release. Spectral diffusion spreads captured energy locally. Instantaneous frequency estimates drive resynthesis with bounded cents drift, stereo movement and smooth overlap-add. Freeze retains the captured spectral memory and keeps the original source active. The dry path has zero latency. Six factory settings cover the reference and alternative musical uses.

## Verification
Tests/engine_tests.cpp is independent of JUCE. Run g++ -std=c++17 -O2 -ISource Tests/engine_tests.cpp -o engine_tests and execute the binary. These tests passed locally at 44.1, 48, 88.2, 96 and 192 kHz. CI builds JUCE 9.0.6 from its pinned tag. The workflow tests DSP, takes native UI snapshots, verifies architectures and checks the AU with auval. Native builds, real DAW scans, listening evaluation and visual sign-off are pending.
