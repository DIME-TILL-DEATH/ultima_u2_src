# Modulation FX — полные оригинальные DSP-файлы, reference only

По поручению владельца выделены пять модулей из workspace_amt_ultima_f7.zip, amt_ultima_f7_modulation/src/application/. Файлы сохранены **побайтово без редактирования**, в архиве [dsp-original.tar.gz](dsp-original.tar.gz) (5211 bytes; Git blob 97b7c47e06ab064a93741045d579da296fe7f5b1, совпал с локальной копией). Отдельно сохранён [fx_sin.h](fx_sin.h) — оригинальная LUT, её Git blob b414005309c12ab2ade46ca47dfb539258d2261b совпадает с архивным и с snapshot main. Архив выбран для точного хранения CRLF/LF и передачи неизменённых байтов; исходники доступны при распаковке.

```sh
# from this reference directory; extracts only to a new reference folder
mkdir -p extracted
tar -xzf dsp-original.tar.gz -C extracted
cp fx_sin.h extracted/
```

| File | Bytes | SHA-256 | Function |
|---|---:|---|---|
| moog.cc | 5791 | 729d87bd7f0ba8ca7da868740c11e9632fa8cd6c9bb7b6c7ebea5b6475cc04b1 | Wah (mono/stereo ladder, LFO/DYN/EXP) |
| chorus.cc | 8073 | 03b8cc54e76ae67217a6b66aa39257e307ff8fdb722cd26ff85694d649e91f4a | Chorus 6 modes, Detune, MidSide |
| phaser.cc | 4276 | f05fe4026a8657ff259558a2583f86f0ec6c05b809de6b95cd059634cf169c7c | Stereo Phaser 4/6/8/12 |
| flanger.cc | 4680 | c625e66dd6d8968d4d9b21da806419822709c6888ed9593657a6d381b2b5b8e6 | Stereo Flanger, triple taps |
| tremolo.cc | 2795 | ab19c2faaef5ce5a0950a0446b88ad1b9262256e3b22c3299efa7182b1c37dd6 | Mono/stereo Tremolo |
| fx_sin.h | 101727 | 359ed898d2d99babce5a8f03fb72b230ade11e10fe3c4a98a7da808d2889666d | Sine lookup dependency |

Verify with sha256sum extracted/*.cc extracted/fx_sin.h. Do not add any of these files to the build. They are **not standalone or tested ports**. Original context includes init.h, gui.h, init.cc, adc.cc, audio_process.cc, gui.cc, appdefs.h, math/vdt and target-specific helpers. Retrieve remaining context from original ZIP (paths in [DSP_REFERENCE](../../DSP_REFERENCE.md)); detune window init must be extracted from init.cc:85–86. Full parameter contract in [MODULATION_PRE_POST](../../MODULATION_PRE_POST.md). Before future integration, isolate state, make sample rate/buffers explicit, remove dependency on legacy GUI/IRQ; check ownership/licensing, build and audition. Delay is deferred to specialized Delay audit, not rejected. These files are snapshots, no changes to current firmware.
