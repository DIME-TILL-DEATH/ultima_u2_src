# Матрица исторического функционала и план

Историческая инвентаризация этапа 1, обновлена решениями владельца. L: каталог архива amt_ultima_f7_<имя>/src/application/. C: текущий ultima_u2/src/application/. Номера строк относятся к архиву и закреплённому commit из README. Не приписывать экспериментам статус релизных функций. **Решение владельца: отдельные переключатели PRE/POST у эффектов не переносить.** Модуль имеет фиксированную позицию (например IR, Reverb) либо назначается в один из доступных слотов. Исторический PRE/POST — только описание старой маршрутизации, не параметр новой прошивки. Insert остаётся отдельным модулем внешней петли в совместимых моно-конфигурациях.

| Семейство на сайте (версия) | Исторический проект | Статус |
|---|---|---|
| IR CabSim/Fx 1.05.07 | отдельного одноимённого проекта нет | текущая основа по DSP/GUI |
| Modulation FX 1.02.01 | modulation | включён |
| IR Stereo CabSim 1.02.01 | stereocab | включён |
| Stereo Delay 1.0 | delay | включён |
| Stereo Reverb 1.02.01 | reverb | включён |
| Pre/Post FX 1.02.11 | pre_post | функции включены как модуль Insert, не отдельный профиль |
| BassMix FX 1.01.02 | bass | включён |
| не обнаружена публикация | pitch1 | включён, прототип |
| не обнаружена публикация | oct1 | новая самостоятельная разработка |
| не обнаружена публикация | Mixer1 | исключён |
| не обнаружена публикация | conv1 | исключён |

## Реестр gaps (стабильные ID сохраняем)
| ID | Возможность | Текущая база | Источник и подход |
|---|---|---|---|
| G01 | Wah LPF/HPF/BPF, LFO/DYN/EXP, random; размещение по слотам | не найден | L:pre_post audio_process.cc:192,239, gui.cc:102–108, moog.cc; modulation gui.cc:123–128; изолировать DSP |
| G02 | Chorus X1/S/X3/X3 S, Detune, MidSide Dub | не найден | L:modulation audio_process.cc:149, gui.cc:134–137, chorus.cc; bass audio_process.cc:201–202 |
| G03 | Tremolo mono/stereo, sinus/square/sawtooth, LFO Mod | не найден | L:modulation audio_process.cc:157,182–183; gui.cc:138–140; tremolo.cc |
| G04 | Phaser 12 stages | 4/6/8 в меню | L:pre_post gui.cc:110–112, modulation gui.cc:129–131; сравнить phaser.h |
| G05 | Compressor placement (исторический PRE/POST) | отдельный переключатель исключён | Закрыто как самостоятельная функция по решению владельца: фиксированная позиция или доступный слот. Исторические доказательства L:bass audio_process.cc:192,227; [BASSMIX](BASSMIX.md) |
| G06 | L/R Input Mix + FS зеркальный баланс | не найден | L:bass audio_process.cc:178–184, gui.cc:835–847; [BASSMIX](BASSMIX.md), новый routing |
| G07 | DI/Dry IN L+R на R | не найден | L:bass audio_process.cc:184,315–316, gui.cc:126,1631–1647; [BASSMIX](BASSMIX.md), out_r_DI / outR_sel |
| G08 | True Stereo CabSim: два IR, два уровня, linked EQ/filters с независимым состоянием, явные имена и legacy fallback | один IR; WAV Browser уже есть | [STEREO_CABSIM](STEREO_CABSIM.md); L:stereocab audio_process.cc:125–177, init.cc:36–46,85–90, gui.cc:327–437 |
| G09 | True Stereo Delay + ER | mono→stereo | [STEREO_DELAY](STEREO_DELAY.md), полные DSP-оригиналы сохранены |
| G10 | True Stereo Reverb | mono→stereo | [STEREO_REVERB](STEREO_REVERB.md), полные DSP-оригиналы сохранены |
| G11 | Gold Verb | не равен Early Reflections из snapshot | 8 comb + 4 allpass на канал, L:reverb Reverb/reverb.cc:9–10,122–229,250–274; [STEREO_REVERB](STEREO_REVERB.md) |
| G12 | Freeze latching/momentary | не найден | [STEREO_REVERB](STEREO_REVERB.md): Gold unity-magnitude feedback, Hall/Room/Plate max time; validate hold, Spring/Gate/Reverse excluded historically |
| G13 | Stereo Wah/Phaser/Flanger/Chorus | mono Phaser/Flanger | L:modulation audio_process.cc:129–158 |
| G14 | Pitch Shift / Glissando / Direct / EXP / FS | не найден | [PITCH_AND_OCTAVE](PITCH_AND_OCTAVE.md), 15 интервалов, phase vocoder prototype, оригинал сохранён; до использования исправить bounds и проверить лицензию/задержку |
| G15 | Mixer1 | исключён владельцем | никаких задач переноса |
| G16 | Conv1 | исключён владельцем | никаких задач переноса |
| G17 | Octaver | новая разработка | [PITCH_AND_OCTAVE](PITCH_AND_OCTAVE.md), oct1 не содержит подтверждённого алгоритма; собственный DSP, режимы/целевые требования открыты |
| G18 | Дополнительные режимы FS, mappings, независимые pre/post levels | подтверждено историческим кодом; сравнить с финальной базой позднее | L:pre_post gui.cc:127,133,4270–4343; modulation gui.cc:89–93,113,2580–2733 |
| G19 | Insert — внешняя петля PRE/POST для совместимых моно-профилей | не найдено в snapshot IR CabSim/FX | L:pre_post audio_process.cc:185–243,288–332; официальное Pre/Post manual pp.1–2; [INSERT](INSERT.md); НЕ отдельный профиль |
| G20 | TAP для Tremolo, общий tempo с Delay; BYPSS/TAP | не найдено в snapshot | L:modulation gui.cc:113,603–675,2751–2775; tremolo.cc:99–100; GPIO bypass M/gui.cc:2577–2597, [STEREO_DELAY](STEREO_DELAY.md) |
| G21 | BassMix: назначаемый FS выбор Off/Phaser/Chorus и маппинги Mix/Rate/FX; mono Chorus x1/x3 | частично | L:bass gui.cc:95–99,155–160,943–948; adc.cc:129–149; использовать общие модули Modulation и новую интеграцию |


## Этапы
1. [x] Инвентаризация исторических проектов и предварительная матрица.
2. [x] Снимок текущих возможностей для сравнения достаточен. Дальнейший аудит текущих багов, рефакторинга, параметров и приложения вне scope по уточнению владельца.
3. [x] Modulation/Pre-Post: G01–G04, G13, G18–G20. Первый подробный проход: [MODULATION_PRE_POST.md](MODULATION_PRE_POST.md), [DSP_REFERENCE.md](DSP_REFERENCE.md). Основные эффекты, параметры/defaults/формулы и физическая маршрутизация описаны; [полные исходники DSP](reference/modulation/README.md) сохранены. Insert — модуль, не профиль; cross-reference Delay/TAP/bypass уточнены в [STEREO_DELAY](STEREO_DELAY.md); аппаратные проверки будущие.
4. [x] BassMix: G05–G07, G21, контроллеры/маршрутизация — [BASSMIX.md](BASSMIX.md); требования Delay/Reverb сверены на этапе 6; использовать специализированные алгоритмы вместо неактивной ветки BassMix.
5. [x] Stereo CabSim: G08 — [STEREO_CABSIM.md](STEREO_CABSIM.md), [IR_BROWSER.md](IR_BROWSER.md), два IR и уровни, общие параметры EQ/filters, независимые состояния, явные имена и legacy fallback; проверки на железе в будущем.
6. [x] Stereo Delay/Reverb: G09–G12, G20 — [STEREO_DELAY.md](STEREO_DELAY.md), [STEREO_REVERB.md](STEREO_REVERB.md), [reference/spatial](reference/spatial/README.md); статическое исследование, аппаратная верификация и окончательная политика mix/freeze позднее.
7. [x] Pitch1: G14; Octaver: G17 — [PITCH_AND_OCTAVE.md](PITCH_AND_OCTAVE.md), [reference/pitch](reference/pitch/README.md); статический аудит, новая разработка и тестирование в будущем.
   - [x] Поперечный аудит хранения пресетов всех архивных проектов (Mixer1/Conv1 только имена/формат, без возврата функций): [LEGACY_PRESET_STORAGE.md](LEGACY_PRESET_STORAGE.md).
8. [ ] Итоговые конфигурации, слоты обработки/данных и формат новой записи максимально унифицировать с CP100FX. Папки и выбор legacy .ult по фиксированному приоритету утверждены: редкие первыми, заводская CabSim/FX последней; полный порядок TBD, даты исключены. IR и NAM — ссылки на общие файлы без автоматического дублирования; IR может лежать в /Impulses или папке пресета. Формат ссылок согласовать с CP100FX. Детали [LEGACY_PRESET_STORAGE.md](LEGACY_PRESET_STORAGE.md), [USER_FLASH_STORAGE.md](USER_FLASH_STORAGE.md). Совместимость PangaeaApps, ресурсы каждой конфигурации, критерии тестов и порядок реализации — открыто.

## Шаблон спецификации
ID, назначение, точные исторические пути/строки, подтверждение исполняемого DSP; topology и state machine; параметры raw / display / physical units / default / range / step / mapping; bypass, контроллеры, latency, reset, tails; зависимости и границы DSP-модуля; политика повторного использования или самостоятельной реализации; storage и версия схемы; интеграция в профиль, RAM/CPU/Flash; критерии приёмки. Не писать реализацию на этапе документации. Если факт не установлен, обозначить это явно.
