# Матрица исторического функционала и план

Историческая инвентаризация этапа 1, обновлена решениями владельца. L: каталог архива amt_ultima_f7_<имя>/src/application/. C: текущий ultima_u2/src/application/. Номера строк относятся к архиву и закреплённому commit из README. Не приписывать экспериментам статус релизных функций.

| Семейство на сайте (версия) | Исторический проект | Статус |
|---|---|---|
| IR CabSim/Fx 1.05.07 | отдельного одноимённого проекта нет | текущая основа по DSP/GUI |
| Modulation FX 1.02.01 | modulation | включён |
| IR Stereo CabSim 1.02.01 | stereocab | включён |
| Stereo Delay 1.0 | delay | включён |
| Stereo Reverb 1.02.01 | reverb | включён |
| Pre/Post FX 1.02.11 | pre_post | включён |
| BassMix FX 1.01.02 | bass | включён |
| не обнаружена публикация | pitch1 | включён, прототип |
| не обнаружена публикация | oct1 | новая самостоятельная разработка |
| не обнаружена публикация | Mixer1 | исключён |
| не обнаружена публикация | conv1 | исключён |

## Реестр gaps (стабильные ID сохраняем)
| ID | Возможность | Текущая база | Источник и подход |
|---|---|---|---|
| G01 | Wah LPF/HPF/BPF, LFO/DYN/EXP, random, PRE/POST | не найден | L:pre_post audio_process.cc:192,239, gui.cc:102–108, moog.cc; modulation gui.cc:123–128; изолировать DSP |
| G02 | Chorus X1/S/X3/X3 S, Detune, MidSide Dub | не найден | L:modulation audio_process.cc:149, gui.cc:134–137, chorus.cc; bass audio_process.cc:201–202 |
| G03 | Tremolo mono/stereo, sinus/square/sawtooth, LFO Mod | не найден | L:modulation audio_process.cc:157,182–183; gui.cc:138–140; tremolo.cc |
| G04 | Phaser 12 stages | 4/6/8 в меню | L:pre_post gui.cc:110–112, modulation gui.cc:129–131; сравнить phaser.h |
| G05 | Compressor PRE/POST | фиксированная позиция | L:bass audio_process.cc:192,227; gui.cc:116,148 |
| G06 | L/R Input Mix | не найден | L:bass audio_process.cc:178–184, gui.cc:95,116; новый routing |
| G07 | DI/Dry IN L+R на R | не найден | L:bass audio_process.cc:184,315–316, gui.cc:126; out_r_DI / outR_sel |
| G08 | True Stereo CabSim, два IR | один IR | L:stereocab audio_process.cc:125–151, gui.cc:323–432; cab_inst/cab_instr |
| G09 | True Stereo Delay + ER | mono→stereo | L:delay audio_process.cc:104–127; delay.cc, early.cc |
| G10 | True Stereo Reverb | mono→stereo | L:reverb audio_process.cc:109–116; Reverb/reverb.cc:238+ |
| G11 | Gold Verb | эквивалентность не установлена | L:reverb gui.cc:67; Reverb/reverb.cc; сравнить DSP |
| G12 | Freeze latching/momentary | не найден | L:reverb gui.cc:64–66; Reverb/reverb.cc:213,277–333 |
| G13 | Stereo Wah/Phaser/Flanger/Chorus | mono Phaser/Flanger | L:modulation audio_process.cc:129–158 |
| G14 | Pitch Shift / Glissando / Direct / EXP / FS | не найден | L:pitch1 audio_process.cc:116–171; smbPitchShift.cc; gui.cc:70–75,344–431; прототип |
| G15 | Mixer1 | исключён владельцем | никаких задач переноса |
| G16 | Conv1 | исключён владельцем | никаких задач переноса |
| G17 | Octaver | новая разработка | L:oct1 audio_process.cc:112–135 — отрицательное свидетельство готовности; собственный DSP |
| G18 | Дополнительные режимы FS, mappings, pre/post preset volume | проверка | L:pre_post gui.cc:127,133; modulation gui.cc:113 |

## Этапы
1. [x] Инвентаризация исторических проектов и предварительная матрица.
2. [ ] Паспорт текущего IR CabSim/FX: карта enum/defaults и storage, DSP/ресурсы — зафиксированы; полный параметрический контракт UI, контроллеров, версия протокола, PangaeaApps, официальное описание — остаются; аппаратные тесты позже.
3. [ ] Modulation/Pre-Post: G01–G04, G13, соответствующие G18. Извлечь меню, диапазоны, режимы, зависимости и модули отдельно.
4. [ ] BassMix: G05–G07, контроллеры/маршрутизация.
5. [ ] Stereo CabSim: G08, IR storage и фильтры по каналам.
6. [ ] Stereo Delay/Reverb: G09–G12, варианты алгоритмов, хвосты, freeze, ресурсы отдельного профиля.
7. [ ] Pitch1: G14; Octaver: G17. Независимые спецификации и будущие тесты DSP.
8. [ ] Итоговые профили, формат, совместимость PangaeaApps, ресурсы каждого профиля, критерии тестов и порядок будущей реализации.

## Шаблон спецификации
ID, назначение, точные исторические пути/строки, подтверждение исполняемого DSP; topology и state machine; параметры raw / display / physical units / default / range / step / mapping; bypass, контроллеры, latency, reset, tails; зависимости и границы DSP-модуля; политика повторного использования или самостоятельной реализации; storage и версия схемы; интеграция в профиль, RAM/CPU/Flash; критерии приёмки. Не писать реализацию на этапе документации. Если факт не установлен, обозначить это явно.
