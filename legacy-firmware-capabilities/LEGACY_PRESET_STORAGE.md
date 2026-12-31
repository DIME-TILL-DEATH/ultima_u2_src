# Исторические пресеты и системные настройки всех firmware — cross-audit

Основание: повторное чтение ZIP workspace_amt_ultima_f7.zip, в каждой папке amt_ultima_f7_<family>/src/application/ (ниже L:<family>), и snapshot актуального IR CabSim/FX d5828215fdbca7ad89335309e34c4568112802b3 (C: ultima_u2/src/application/). Не аудит дефектов текущего firmware; только исторический формат/совместимость. Для Mixer1/conv1 исследованы только метаданные хранения в ответ на вопрос владельца; функционал остаётся исключён. В ZIP нет файлов с расширением .ult, поэтому выводы о записях получены из исходников, не из реального образа FAT или теста обновления. Утверждён только принцип явного имени IR и fallback старых пресетов; финальная схема не утверждена.

## 1. Ответ на главный вопрос
Не универсальный файл на все firmware. Общая FAT файловая система, 49 общих номерных каталогов (FS_PRESETS_COUNT, src/include/platform_config.h). В каждом каталоге своё имя файла для каждого семейства. /%2 в emb_printf — шаблон имени номерного каталога. /system.ult — общий файл системных настроек. /Impulses — общая библиотека WAV. Внутри номерного каталога могут лежать WAV, общие для IR-прошивок. На старте соответствующее firmware создаёт каталог, если нет, открывает собственный .ult с FA_OPEN_ALWAYS и проверяет его чтением. Если read возвращает 0 (отсутствие/пустой файл/ошибка), check_preset пишет default; чужие .ult не читаются и не стираются в этих функциях. Обычная смена firmware при сохранении FAT не конвертирует параметры из другого .ult, просто открывает свой. При возвращении — свои сохранённые значения. Фактическое сохранение FAT при bootloader update не проверено; fs_browser код делает f_mkfs при неудачном mount, поэтому это не гарантия всех сценариев.

Пример логической структуры при последовательном запуске нескольких firmware (не реальный dump):
```text
/
  system.ult
  Impulses/
    cab_A.wav
    cab_B.wav
  01/
    preset_cab.ult
    preset_cabS.ult
    preset_bass.ult
    preset_pre.ult
    preset_mod.ult
    preset_del.ult
    preset_rev.ult
    preset_pitch.ult
    Cab_A.wav
    Cab_B.wav
  02/
    ...
  ...
  49/
```
Каждая firmware создаёт свой файл для всех 49 каталогов, а не все файлы сразу. Не утверждаем, что конкретный прибор содержал одновременно все файлы.

## 2. Имена, размеры, смещения и исходники

| Family | File within /NN | Nominal bytes | Payload capacity (write) | Read → runtime | Source: fs_browser.cc check_preset; gui.cc load/save |
|---|---|---:|---:|---:|---|
| IR CabSim/FX (snapshot C:) | preset_cab.ult | 256 | 226 | 226 | 248–270; 1411–1469 |
| BassMix | preset_bass.ult | 256 | 226 | 225 | 248–271; 1156–1160,1199–1204 |
| Pre/Post | preset_pre.ult | 256 | 226 | 225 | 250–273; 1088–1092,1137–1140 |
| Modulation | preset_mod.ult | 256 | 226 | 225 | 248–271; 452–456,475–478 |
| Stereo CabSim | preset_cabS.ult | 128 | 98 | 97 | 262–285; 469–473,569–572 |
| Stereo Delay | preset_del.ult | 128 | 98 | 97 | 262–285; 181–187,216–220 |
| Stereo Reverb | preset_rev.ult | 128 | 98 | 97 | 262–285; 176–182,228–232 |
| Pitch1 (prototype) | preset_pitch.ult | 128 initial | 64 | 64 | 229–254; 91–106,130–146 |
| Oct1 (prototype) | none confirmed | — | — | — | no gui.cc / fs_browser.cc, only inherited gui.h~ and prog_init |
| Mixer1 (excluded; metadata only) | mixer1.ult | 128 | 98 | 97 | 262–285; 214–218,249–252 |
| Conv1 (excluded; metadata only) | preset_pitch.ult | 128 initial | 64 | 64 | 229–254; 91–104,124–140 |

Pitch/Conv1 reuse SAME path and layout, unlike other families: cannot discriminate these prototypes by filename or size. Do not treat either as compatible by name alone. No functional work for excluded projects.

### Normal 128/256-byte record
| File offset | Bytes | Meaning |
|---|---:|---|
| 0..14 | 15 | display name line 1 (imya) |
| 15..29 | 15 | display name line 2 (imya1) |
| 30..127 or 255 | 98 or 226 | raw parameter bytes, ordered by local GUI enum; not common schema |
Normal save makes three offset writes (0,15,30) and uses local prog_data. No version, magic, profile_id or CRC found in written/read record. Name lines are raw bytes, not format tags. The file name distinguishes family. Read copies 127-30 or 255-30 in older archives, vs 128-30/256-30 written; BassMix default initialization also loops 255-30. These historical asymmetries should be recorded for import, not reproduced. File write FA_OPEN_ALWAYS|FA_WRITE then f_lseek and f_write, no f_truncate in normal writer; tail can persist if record previously longer. check_preset uses !read(...) rather than full-size validation. A nonzero short file may bypass defaults. New importer should validate expected size and bounds, never assume trailing bytes are valid fields.

### Pitch1/Conv1 record
| File offset | Bytes | Meaning |
|---|---:|---|
| 0 | 1 | fs_but (saved active flag, not format marker) |
| 1..15 | 15 | display name line 1 |
| 16..30 | 15 | display name line 2 |
| 31..94 | 64 | raw params |
| 95..127 | 33 | reserved/uninterpreted tail in nominal initial file |
check_preset initializes only ten raw bytes from prog_init+1 and writes whole 128-byte buffer; prog_write writes only 0..94, does not truncate. gui.cc reads up to 128, copies first 64 payload bytes; do not assume initialized/zero tail. Explicitly classify Pitch/Conv1 ambiguity. Pitch fs_but preserved across preset load. Actual oct1 has no active preset loader; default array is leftover, not evidence of format.

### Flags inside ordinary formats (not version)
- Delay & Reverb share largely identical enum, raw using_pres=44 (file offset 74). prog_write sets 1; prog_ch if zero sets prog_flag to display unused/factory status (delay gui.cc:199,215; reverb:203,227). Not a format version or family ID. r_freez and fsw_typ are effect controls. eff_typ reserved/legacy selector, not a serialization header.
- Cabinet projects prog_flag reflects presence of WAV (e.g. BassMix gui.cc:768–780; Stereo CabSim 351+). No persistent header tagging firmware.
- Modulation/PrePost/Bass use enable flags / controller assignments; no general version marker identified. Snapshot base has load-time default substitution if first four Phaser or Flanger fields sum to zero (C:gui.cc:1427–1432); heuristic for older missing values, not migration across families.
- Distinct payload sizes aren't sufficient to identify the format: all normal records share name offsets and lengths within groups, but parameter semantics differ. No common migration code decoding other family's file observed.

## 3. Raw parameter layouts: not a common superset
Indices parsed from actual gui.h enums (comments excluded). enum values are payload-relative, file offset +30 (+31 for Pitch). Gaps via explicit assignments not data tags.
| Family | Active enum span | Selected evidence |
|---|---|---|
| BassMix | pdCount=176; 175 named (gap 58) | raw 0 inp_m,1 ng_on,2 p_c_on,3 moog_on,4 mog_mix; raw 59 d_fed; 172 del_ex_tap,173 ir_mix,174 Tu,175 sel_tu |
| Modulation | pdCount=203; 141 named | raw 0 moog_on,1 mog_mix,2 mog_typ,3 mog_mod,4 mog_rate; c_on=200,ifs_type=201,del_ex_tap=202; reserved gaps |
| Pre/Post | explicit end at raw 255, no pdCount | raw 0 compr_on,1 c_thr,2 c_rat,3 c_vol; d_fed=76; fil_onof=253,faz_onof=254,mog_onof=255 not in 226-byte payload |
| Stereo CabSim | pdCount=26 | raw 0 cab_on,1 pr_on,2 hip_on,3 lop_on,4 eq_on; 23 cab_vol,24 cab_vol2,25 pres_lev |
| Stereo Delay | pdCount=47, 46 named | raw 0 eff_on,1 eff_typ,2 r_vol,3 r_typ; 16 d_fed,42 early_vol,43 ear_siz,44 using_pres,45 fsw_typ,46 del_ex_tap |
| Stereo Reverb | pdCount=46,45 named | same shared enum prefix as Stereo Delay; 44 using_pres,45 fsw_typ |
| Pitch1 | pdCount=8 | raw 0 pitch_shift,1 pitch_gliss,2 gliss_dir,3 pitch_vol,4 dir_on,5 ex_vol_lo,6 ex_vol_hi,7 ex_pitch_on |
| IR CabSim/FX snapshot | see BASELINE_PARAMETER_MAP.md | separate historical map, only comparison, not active schema proposal |

Example: byte 30 (raw 0) means Input Mix in BassMix, Wah enable in Modulation, Compressor mode in Pre/Post, CabSim enable in Stereo CabSim, effect enable in Delay/Reverb. So copying same offsets across firmware corrupts meaning. Even similar algorithms have raw index/scale differences (see STEREO_DELAY/STEREO_REVERB). No merging individual effect parameters from multiple .ult files in legacy code. Future migration via typed semantic field conversion, not memcpy raw enum, preserve names and mappings where supported, do not restore obsolete PRE/POST selectors.

## 4. system.ult: global common struct, partial compatibility
All included projects except oct1 explicitly read/write same root /system.ult (Pitch relative "system.ult", same root). Raw sizeof(system_file_t), not versioned file. Headers:
- pitch1 gui.h:12–25; stereocab:27–39: common prefix only.
- reverb:22–40; current snapshot gui.h:60–78: prefix + gate settings, glob_cab, f_sw_exp.
- bass:54–73; delay:22–41; modulation:50–69: same plus outR_sel.
- pre_post:75–94: same plus PC4_fun INSTEAD of outR_sel.
Standard ARM ABI estimate (uint16 aligned to 2; no packing in these declarations), no actual serialized samples/linker confirmation:
| Offset | Type | Field |
|---:|---|---|
| 0 | u8 | preset_num |
| 1 | padding | not defined field |
| 2..3 | u16 | exp_calib_lo |
| 4..5 | u16 | exp_calib_hi |
| 6 | u8 | exp_On_Off |
| 7 | u8 | fs_inver |
| 8 | u8 | fs_singl_duble |
| 9 | u8 | extFS_type |
| 10 | u8 | preset_old |
| 11 | u8 | midi_ch |
| 12 | u8 | gat_on |
| 13 | u8 | gat_thresh |
| 14 | u8 | gat_att |
| 15 | u8 | gat_dec |
| 16 | u8 | glob_cab |
| 17 | u8 | f_sw_exp |
| 18 | u8 | outR_sel OR PC4_fun |
| 19 | padding | in 20-byte variants |
Expected struct sizes: Pitch1/StereoCab 12; Reverb/snapshot base 18; Bass/Delay/Modulation/PrePost 20. FS writer seeks offset 0, writes sizeof(local struct), not truncating. Shorter variant writes shared prefix and leaves old tail; longer reads can interpret tail of other firmware or retain default on missing bytes. Even common prefix enum semantics differ (gui.cc fs_inv tables: bass:143, pre_post:169 = Direct/Inverse/MIDI/2-Preamps/CTR A; modulation:122, delay:91 = Direct/Inverse/MIDI/CTR A; reverb:83, stereocab:96 = Direct/Inverse/MIDI). Raw 3 means different modes. Expression calibration, MIDI channel and selected preset physically shared; no independent last preset per family, no active firmware tag, no system schema version. Scope: historical cross-firmware compatibility, not current firmware refactoring.

## 5. WAV files shared despite isolated .ult files
Mono CabSim family loads first *.wav (bass fs_browser.cc:232–247 and pre_post:234–249); StereoCab loads first and second (stereocab fs_browser.cc:234+). Neither saves explicit names inside preset params. Bass/PrePost write_impulse in fs_browser.h:99–157 can remove first matching destination WAV and replace it with source/current selection; erase_cur_preset:81–98 removes WAV and resets own .ult. StereoCab fs_browser.h:81–113 erases one/two WAV then resets own .ult, gui.cc:537–572 writes WAV and params. Consequently independent parameter files did NOT protect IRs of other firmware, including second stereo IR. User decision explicit names + empty legacy fallback solves selection ambiguity, but file lifecycle also must prevent removing another profile's reference. See IR_BROWSER.md.

## 6. Future scheme — proposals, not approved implementation
Three reasonable options: (A) preserve common /NN layout with separate versioned profile .ult (closest to legacy, independent edits); (B) per-profile banks/directories with explicit refs to shared library; (C) versioned container record with profile subrecords (can keep one file but must not overwrite inactive profiles and require robust atomic writes). No choice made. Prefer explicit profile ID + schema version + stable typed module/slot IDs; per-profile names, assignments, parameters, last/previous preset and IR refs; shared hardware calibration only where meaningful, profile-specific mode enum/flags in separate state. Keep inactive profile data untouched. Global hardware settings separate from profile state. Don't require all DSP states allocated simultaneously. Explicit IR names, preserve legacy fallback, do not delete referenced assets; choose copy/reference/cleanup policy.
Import: detect legacy family via name, validate length, map semantic IDs and parameter transforms from docs, reject unknown/ambiguous record or require explicit family, keep originals/read-only until user saves converted version. Pitch/Conv1 must not auto-discriminate. Do not use padding or using_pres as version. Preserve old file names if compatibility demanded; use explicit marker/version for new records, decide atomicity/rollback and application protocol after owner selects architecture. Tests: 49 preset indices, two profiles same number different names/parameters, save A then B then recall A, shared vs per-profile last preset, truncated/oversized/unknown/ambiguous records, defaults, old empty IR names, explicit missing IR, preserve other profile's WAV, short/long system structs, external FS modes, power loss during save. No real FAT image or actual cross-flash test performed, no code changed.

## 7. Утверждённое направление новой системы хранения (2026-12-31)
Решение владельца (2026-12-31): сохраняем организацию пресетов по папкам. При открытии папки без файлов пресетов выбирается новая конфигурация (перечень и default TBD); при наличии поддерживаемых legacy .ult выбираем по фиксированному приоритету семейства; даты не используются. Формат новой записи, схема данных и слоты обработки будут максимально унифицированы с CP100FX; точное устройство ещё не согласовано, не проектировать окончательный формат до сверки с CP100FX.

Правило открытия, на уровне требований:
```text
Open preset folder
  enumerate preset .ult files
  no preset files -> choose new configuration (TBD)
  otherwise -> choose highest-priority supported legacy family (no timestamps)
               open its .ult using applicable decoder
```
Рабочая интерпретация: отсутствие файлов пресета означает отсутствие .ult, а не WAV/посторонних файлов; папка только с WAV сохраняет legacy fallback. Не создавать автоматически legacy .ult при открытии или инициализации новой схемы. Не изменять файлы при чтении. Legacy декодер определять по имени, неоднозначный Pitch/Conv1 отдельно. Неизвестные/исключённые файлы не являются кандидатами поддерживаемых семейства; политика папки только с такими файлами, повреждённой записи высокого приоритета и сосуществования нового формата с legacy требует согласования. Формат новой записи, идентификаторы, сериализация параметров и слотов отложены до сверки с CP100FX. Даты не используются ни как primary, ни как tie-break.

## 8. Уточнение IR copy vs reference
В зафиксированной IR CabSim/FX функция write_impulse (fs_browser.h:99–157) при load_i!=0 строит путь browser.buf + browser.fno.fname, f_open FA_READ, f_read, f_close; удаляет первый WAV назначения, открывает destination/name с FA_CREATE_ALWAYS|FA_WRITE и f_write. При load_i==0 копирует WAV из исходной папки пресета. В GUI browser_init и browser_menu (gui.cc:891–914,2153–2228) wav_read подгружает IR для preview; подтверждение выставляет load_i=1, а prog_write (1463–1469) выполняет запись .ult и физическую копию WAV. При загрузке check_wave (fs_browser.cc:232–247) находит WAV в папке, а не по постоянной ссылке на /Impulses. Это уже подтверждённая историческая семантика. Новая утверждённая схема противоположна исторической: сохранять явную ссылку на существующий файл в /Impulses или в папке пресета, без автоматического копирования. Аналогично предусмотреть ссылки на NAM из библиотеки моделей. Точный формат ссылки согласовать с CP100FX. Политика удаления/замены общего WAV должна учитывать все .ult в папке, а не удалять первый найденный. См. IR_BROWSER.md.

## 9. Уточнение запуска пустого устройства и timestamp (повторная проверка ZIP)
Решение владельца: открытие legacy-пресета по фиксированному приоритету семейств firmware, без использования дат файлов. Редкие семейства идут первыми; заводская IR CabSim/FX (preset_cab.ult) — последней среди поддерживаемых legacy-семейств. Точный порядок остальных пока TBD. IR хранить по явной ссылке на файл, обычно в /Impulses, допускается WAV в папке пресета. Автоматически не копировать IR при выборе/сохранении. Предусмотреть библиотеку NAM и ссылки на модели; экономить общее пользовательское Flash-хранилище, не дублировать данные.

В каждом активном архивном проекте fs_browser_task_t::code() вызывает start(), start() вызывает fscheck(). При неуспешном f_mount выполняется f_mkfs("", FM_ANY, 0, buf, FF_MAX_SS), повторный mount; затем /system.ult, цикл i=1..FS_PRESETS_COUNT=49, существующая папка или mkdir, открытие собственного .ult FA_OPEN_ALWAYS (Pitch1/Conv1 исключение: f_open в fscheck закомментирован, но check_preset создаёт его). Затем gui_task_t::code() вызывает preset_check() → check_preset(), читает каждую запись; if(!read(...)) пишет default. Это происходит без пользовательского Save. При MSC stop (msc.cc:35–45; PrePost +1) fs_browser_task->start(), gui_task->preset_check(), prog_ch(): после USB форматирования или удаления файлов на ПК и возврата в normal GUI снова заполняются отсутствующие/пустые записи своего семейства. Не все mount failures являются пустым устройством; этот исторический autoformat не переносить автоматически.

| Family | fscheck / check_preset (fs_browser.cc) | GUI preset_check call (gui.cc) | file |
|---|---|---:|---|
| BassMix | 59–144 / 248–271 | 1264 | preset_bass.ult |
| Modulation | 59–144 / 248–271 | 521 | preset_mod.ult |
| PrePost | 59–146 / 250–273 | 1205 | preset_pre.ult |
| StereoCab | 61+ / 262–285 | 606 | preset_cabS.ult |
| Delay | 61+ / 262–285 | 247 | preset_del.ult |
| Reverb | 61+ / 262–285 | 259 | preset_rev.ult |
| Pitch1 | 43+ / 229–254 | 236 | preset_pitch.ult |
| Mixer1 (storage only) | 61+ / 262–285 | 273 | mixer1.ult |
| Conv1 (storage only) | 43+ / 229–254 | 230 | preset_pitch.ult |
| current pinned snapshot | 59–144 / 248–270 | 1532 | preset_cab.ult |
| Oct1 | no active fs_browser.cc/gui.cc found | — | none confirmed |

All 10 archived src/include/ffconf.h:242–245 and pinned snapshot same path/lines:
```c
#define FF_FS_NORTC     1
#define FF_NORTC_MON    1
#define FF_NORTC_MDAY   1
#define FF_NORTC_YEAR   2018
``
FatFs with no RTC assigns fixed 2018-01-01 for writes (normally 00:00); files from host USB MSC can have real host timestamps. Thus same date frequent, not just FAT 2-second granularity. Even a newer date may correspond to auto-created default, not user edit. Sequential firmware installs preserving FAT can accumulate 8 unique included preset file names per directory (including base and Pitch1), 9 including Mixer1; Conv1 collides with Pitch1, Oct1 no proven format. Older firmware default creation does not generally overwrite nonempty files of same/other family. Actual device disk contents and flash update persistence not verified.

Opening: fixed family priority, no date/name sorting. Factory IR CabSim/FX last, rare families first. using_pres (Delay/Reverb) документирован как исторический факт; не вводить автоматическую эвристику заводских параметров, изменяющую утверждённый приоритет, без решения владельца. Точный порядок редких семейств TBD. Сохранять default в RAM до явного Save (ранее предложенное правило для пустых папок); формат новой записи и политика совместного присутствия legacy/new TBD. Не переписывать и не удалять старые записи при открытии.

## 10. Утверждённое правило выбора legacy и общих ресурсов
Решение владельца: открытие legacy-пресета по фиксированному приоритету семейств firmware, без использования дат файлов. Редкие семейства идут первыми; заводская IR CabSim/FX (preset_cab.ult) — последней среди поддерживаемых legacy-семейств. Точный порядок остальных пока TBD. IR хранить по явной ссылке на файл, обычно в /Impulses, допускается WAV в папке пресета. Автоматически не копировать IR при выборе/сохранении. Предусмотреть библиотеку NAM и ссылки на модели; экономить общее пользовательское Flash-хранилище, не дублировать данные.

Таблица поддерживаемых кандидатов (не порядок приоритета): preset_bass.ult, preset_mod.ult, preset_pre.ult (миграция в Insert/совместимую конфигурацию, НЕ отдельный новый профиль), preset_cabS.ult, preset_del.ult, preset_rev.ult, preset_pitch.ult (прототип, неоднозначен с Conv1), preset_cab.ult (заводской, последний). Mixer1/Conv1 не возвращаются в scope. Частота использования остальных семейств не измерялась; точный порядок не выдумывать. Новый формат и его приоритет над legacy согласовать отдельно. Если обнаружен поддерживаемый legacy-файл, выбирается наиболее приоритетное семейство из присутствующих, а не последнее изменённое; FAT fdate/ftime игнорировать. Не использовать алфавитную сортировку как замену таблицы.

Ссылки на ресурсы должны отличать библиотечный путь от пути в папке пресета, включая совпадающие имена. Не ограничиваться basename. Примеры логических путей /Impulses/Cab_A.wav и /01/Cab_B.wav (это примеры, не утверждённая бинарная сериализация). Legacy пустое поле — поиск WAV непосредственно в папке пресета, один валидный IR может обслужить L/R. После сохранения в новом формате хранить resolved reference, не копировать файл. Предусмотреть общий механизм resource reference для NAM, без утверждения пути каталога, формата модели, размера/числа моделей или DSP реализации NAM. При Save As сохранять идентичную ссылку на выбранный ресурс, не перемещать её автоматически на одноимённый WAV в другой папке. Удаление пресета не должно автоматически удалять используемые другими пресетами ресурсы. Обработка missing/invalid ref, переносимость папки, переименование и удаление файлов через USB, политика ручного удаления и проверка свободного пространства — будущая спецификация. 
