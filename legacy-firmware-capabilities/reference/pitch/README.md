# Pitch1 DSP — original prototype reference, not approved for integration

Original bytes extracted from workspace_amt_ultima_f7.zip, amt_ultima_f7_pitch1/src/application/smbPitchShift.cc (185 lines, 6120 bytes), SHA-256 78c06a3628dcf1010a0ed75525592a67bbc0e52e4ce5c36be77348a98e126b11.
[smbPitchShift.cc.gz](smbPitchShift.cc.gz) is exact gzip of original, 1990 bytes, Git blob 9080bc011c4a8341e89e9cb35661236df7aa03f5, verified against local generated blob hash. 
```sh
mkdir -p extracted
gzip -dc smbPitchShift.cc.gz > extracted/smbPitchShift.cc
sha256sum extracted/smbPitchShift.cc
```
Dependencies: appdefs.h, init.h, vdt/vdt.h, arm_math.h, math.h; FFT_SIZE=1024, block_samples=64, osamp=16, declared sampleRate=37000; external pitch_volume, pitch_mute; sqrt_f32_main, fast trig helpers, CMSIS radix4 FFT. Full source context in ZIP: gui.cc/h, init.cc/h, audio_process.cc, adc.cc. See [PITCH_AND_OCTAVE](../../PITCH_AND_OCTAVE.md) for all parameters, control state, resource estimates and limitations. **Critical out-of-bounds spectral-bin writes for upward pitch**; do not compile/run as-is. License/attribution not established. Only archived original to enable future algorithm comparison. No source was modified, no build/audio testing. Oct1 is not saved as reusable DSP because there is no verified working algorithm.
