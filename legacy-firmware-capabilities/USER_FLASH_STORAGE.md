# Ultima U-2 — user Flash storage, hardware and allocation budget

## Hardware confirmed from supplied schematic
F7_v1C-circuit.PDF, PDF page 2 (Pangaea ULTIMA Digital, Project F7/H7 Rev.1C dated 30.01.2020): D1D = SST26VF032B, CE/SCK/IO0..3 connected to QPI_NCS/QPI_CLK/QPI_IO0..3 of D3D STM32F765VGT. [Microchip product data](https://www.microchip.com/en-us/product/SST26VF032B): 32 Mbit external SQI Flash, 4 KiB erase sector, 256-byte page program. Capacity = 4,194,304 bytes = 4096 KiB = 4 MiB (not 32 MB). This is separate from internal MCU firmware Flash. Physical part based on Rev.1C drawing, not read JEDEC ID on actual units; other HW variants unverified. Do not equate physical capacity with usable/free FAT capacity.

## Driver / filesystem evidence
ZIP amt_ultima_f7_bass/src/application/libqflash/storage_qspi.cc:29–31 sector_size=4096, page_size=256; 40–47 init(sector_count); 50–73 read/write whole sectors, erase and program 16 pages; 138–157 disk ioctl sector count from probed sector_count, sector_size=4096, GET_BLOCK_SIZE=1. platform_config.h:115 QSPI_CHIP chip_2, :130 FS_PRESETS_COUNT=49. All 10 archived src/include/ffconf.h:196–197 and pinned snapshot have FF_MIN_SS=FF_MAX_SS=4096. fs_browser.cc:64–86 f_mkfs("",FM_ANY,0,buf,FF_MAX_SS) on mount failure (automatic allocation-unit size), no explicit cluster size. Thus physical sectors 1024 if full chip exposed; actual volume/cluster count and free space depend on chip detected by driver, partition and FAT metadata. No actual FAT image/USB readout, no verified SDK sst26.h in ZIP; exact cluster size must read mounted FAT BPB or f_getfree/GET_SECTOR_COUNT on hardware. 
All archived ffconf.h and pinned current snapshot lines242–245 FF_FS_NORTC=1, FF_NORTC_YEAR=2018, MON=1, MDAY=1. Fixed timestamp; see LEGACY_PRESET_STORAGE.md for consequences.

## Allocation estimate (conditional on 1 cluster = 4096 bytes)
Nonempty small files (128/256-byte .ult) each occupy >=1 cluster; directory clusters also consume capacity. 1024 sample mono 24-bit PCM WAV =3072 B sample data + header/chunks; normally fits one cluster if total <=4096, but actual source WAV sizes/chunks may be larger. No assumption all library files truncated. If cluster >4 KiB costs increase.
| Scenario | Count | Allocated data/directory space |
|---|---:|---:|
| 49 number directories (1 cluster each, minimum) | 49 | 196 KiB |
| One .ult family, 49 files | 49 | 196 KiB |
| 8 included families (including base+Pitch), all automatically initialized | 392 | 1568 KiB (1.53125 MiB, 38.28% physical) |
| 9 distinct legacy filenames including Mixer1 (Conv1 collision) | 441 | 1764 KiB |
| 49 mono IR copies, <=4 KiB each | 49 | 196 KiB |
| 49 stereo pairs of copies, <=4 KiB each | 98 | 392 KiB |
| 8-family + 49 dirs + 98 IR copies | — | 2156 KiB (~52.64% of physical), excludes FAT/partition/reserved/root, /Impulses contents, system.ult, LFN directory overhead, larger cluster/WAV etc. |
| One new .ult per folder + 49 dirs + stereo pairs | — | 784 KiB, same assumptions and exclusions |
A physical copy of a short IR is not inherently prohibitive; larger library, duplicates, accumulating old .ult and larger actual cluster size affect budget more. Measure actual free capacity and representative library to establish remaining budget for the chosen reference model and NAM library. New records >cluster or multiple versions change estimate. FAT lacks reliable links/refcount, so shared refs and safe cleanup must be application logic; explicit names required by owner. 
Owner decision: references to existing IR files in /Impulses or preset folders, no automatic copies. Reserve storage for NAM model library; use shared references, not duplicate models. Legacy family priority replaces timestamp sorting entirely; rare first, factory CabSim/FX last, exact remaining order TBD. Do not erase legacy files. Future storage format/slot/data model aligns with CP100FX. Avoid claiming exact NAM capacity until representative model sizes and allocation overhead measured.
## Future measurement (not performed)
Read JEDEC ID, MSC reported block count and size, FAT BPB sectors/cluster, usable total/free via f_getfree or PC volume properties, catalog file counts/sizes/duplicate content, effect of new record size and 49 dirs. Compare 1 vs 2 IR copies per preset and reference library size, resilience of copy/delete/rename and migration. No hardware connected, no writes, no firmware changes. Source reference only; schematic not added to repository (owner supplied PDF).

## Reference-based budget
With one new .ult per folder, 49 dirs + 49 .ult at 4 KiB/cluster = 392 KiB before FAT, shared library directories, system settings and resources. Compared with 49 mono or 98 stereo per-preset copies, maximum incremental avoided allocation is 196 or 392 KiB under the same short-WAV/cluster assumption (if copies would otherwise exist in addition to shared originals). Actual saving depends on shared usage and already existing legacy files; no automatic removal/migration of legacy WAV or .ult approved. NAM model sizes are not established. Size budget per file = ceil(file bytes / cluster bytes) * cluster bytes for nonempty files, plus metadata; shared model counts once regardless of preset count. Need define NAM supported format and model resource limits together with CP100FX before estimating number of models. No DSP or filesystem implementation.
