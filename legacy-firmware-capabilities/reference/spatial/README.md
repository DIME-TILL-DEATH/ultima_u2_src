# Spatial DSP reference — original files, not integrated

Original bytes extracted from workspace_amt_ultima_f7.zip, paths relative to amt_ultima_f7_delay/src/application/ or amt_ultima_f7_reverb/src/application/. Both tar.gz archives verified by matching local Git blob SHA-1 against GitHub-created blob:
- [delay-original.tar.gz](delay-original.tar.gz), 3011 bytes, Git blob 36ba6df6a98ef180c8844d162cc2b953f279ce5d.
- [reverb-original.tar.gz](reverb-original.tar.gz), 8779 bytes, Git blob fd4ee8ffd8c10776eb81f8d9f339760010eb642b.
- Delay sine LUT fx_sin.h is identical to [reference/modulation/fx_sin.h](../modulation/fx_sin.h) (SHA256 359ed898d2d99babce5a8f03fb72b230ade11e10fe3c4a98a7da808d2889666d); no duplicate.

| Archive | Original relative path | SHA256 |
|---|---|---|
| delay | delay.cc | 09abab7febbbb04948906bc73c74f439c0b5ca097f55f8598b06665f897b673a |
| delay | early.cc | c9f16daf25e67f69f130a4a838d64d520dc71e2c6f10715781a1fbb5b8bb4387 |
| delay | filter_lphp.h | daeb5e0a720a9be2c56c0081e9f987cb552767fabf4b5dabd34a95ec282c52a2 |
| reverb | fpv4-sp-d16-instr.h | 0708818d0b91619b2db587f5b07485206fa271b2a93b9ae23739d989152ec149 |
| reverb | Reverb/DSP_inst.h | a35ccff71d64d6f6e4214230d802b707fa075fb5a43faac7321b43df7023994e |
| reverb | Reverb/hall.cc | beb30220124332250c031bf99288da0441a4618a5a7c9424d5ff4475c71fd9a2 |
| reverb | Reverb/plate.cc | 1388e714f06621064acda8f8645718a61dd4023132d585afa8a0afdb78be5de4 |
| reverb | Reverb/reverb.cc | 1c6f79a04e2c8b92532bc549621f81886c5ffed5febfcf870518e98f60d9e6bf |
| reverb | Reverb/reverb_.cc | 057121310b0911fc62755d2f18c052bb166b236983165a0c8aac7a982ee3a9fa |
| reverb | Reverb/reverb_.h | 8f01ecbe486b88d84e4a7ec405f4f5c971abeda04652559cc5fe63dfde694915 |
| reverb | Reverb/reverse.cc | ca9fbcb9381e46f1dc7750a4e7ed5419366f26bcdc39e6853f3b7d4fc012b1c6 |
| reverb | Reverb/room.cc | 28ec7b50282499c1e5445f12c71e253cb587635c58a20a065ec1de342c3aec9c |
| reverb | Reverb/spring.cc | 50320b1b688722041f8349f703d95a71f91c917cc10148784d8fba910b032156 |

Extract to separate reference directories only:
```sh
mkdir -p extracted/delay extracted/reverb
tar -xzf delay-original.tar.gz -C extracted/delay
tar -xzf reverb-original.tar.gz -C extracted/reverb
cp ../modulation/fx_sin.h extracted/delay/
```
Full context (gui.cc/h, audio_process.cc, init.cc/h, adc.cc and alternative M/B/P delay variants) in original ZIP; source paths/lines in [STEREO_DELAY](../../STEREO_DELAY.md), [STEREO_REVERB](../../STEREO_REVERB.md). Dependencies appdefs.h, math/vdt, init.h, GUI globals and target-specific helpers. No source was modified, compiled or connected to current firmware. DSP reference not standalone and no license review or target measurements yet. Future adaptation must be explicit, not copy whole firmware. The current audit branch contains documentation and these archival references only.
