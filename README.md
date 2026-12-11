# DUKE VST

Windows x64 VST3 sample instrument built with JUCE 8.0.6.

## Current implementation
- Sample loading via JUCE audio formats (WAV/AIFF/FLAC/MP3 where supported).
- MIDI-triggered sample playback with up to 32 voices.
- Pitch tracking, ADSR, Loop and Mono modes.
- Low-pass, band-pass and high-pass filter.
- Eight distortion modes: Tape, Tube, Transistor, Soft Clip, Hard Clip, Downsample, Bitcrush and Fuzz.
- Stereo width and LFO tremolo.
- Parameter state persistence and sample path restoration.

## Build
The GitHub Actions workflow builds the Windows x64 VST3 on a hosted Windows Server 2022 runner. No local Visual Studio C++ workload is required.

The workflow fetches JUCE 8.0.6 during CMake configuration. After a successful run, download the `Duke_VST3_Windows_x64` artifact from the workflow run.

## Local build prerequisites
- Windows 10/11 x64
- Visual Studio 2022 with Desktop development with C++
- CMake 3.22+
- Internet access for the first JUCE fetch

## Status
Source project and CI workflow are being brought up to a verified Windows VST3 build. A successful CI run is required before calling the binary release-tested. The plugin has not yet been validated inside FL Studio.
