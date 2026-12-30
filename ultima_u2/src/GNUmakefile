SRC_DIR=.
include rules.mk

NAM_TARGETS := nam_asm_dtcm nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm nam_asm_dtcm_fold nam_real_clean nam_real_crunch nam_real_highgain nam_listen nam_normal
ifneq ($(filter $(NAM_TARGETS),$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error Select exactly one NAM build target)
endif
endif
.PHONY: $(NAM_TARGETS)

NAM_TEST_FUSED = 1
NAM_TEST_SCHED = 1
NAM_TEST_PIPE = 0
NAM_TEST_T8 = 0
NAM_TEST_FOLD = 0
NAM_TEST_ITCM = 0
NAM_TEST_REAL = 0
nam_asm_dtcm: NAM_TEST_FUSED = 0
nam_asm_dtcm: NAM_TEST_SCHED = 0
nam_asm_dtcm_sched_itcm: NAM_TEST_ITCM = 1
nam_asm_dtcm_fold nam_real_clean nam_real_crunch nam_real_highgain: NAM_TEST_FOLD = 1
nam_real_clean: NAM_TEST_REAL = 1
nam_real_crunch: NAM_TEST_REAL = 2
nam_real_highgain: NAM_TEST_REAL = 3

NAM_TEST_FLAGS = NAM_LISTEN=0 NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1 NAM_BENCH_ITCM=$(NAM_TEST_ITCM) NAM_BENCH_FUSED=$(NAM_TEST_FUSED) NAM_BENCH_SCHED=$(NAM_TEST_SCHED) NAM_BENCH_PIPE=$(NAM_TEST_PIPE) NAM_BENCH_FOLD=$(NAM_TEST_FOLD) NAM_BENCH_T8=$(NAM_TEST_T8) NAM_REAL_MODEL=$(NAM_TEST_REAL) U2_CPU_MHZ=240
$(filter-out nam_normal nam_listen,$(NAM_TARGETS)):
	+$(MAKE) cleans $(NAM_TEST_FLAGS)
	+$(MAKE) alls $(NAM_TEST_FLAGS)

NAM_LISTEN_FLAGS = NAM_LISTEN=1 NAM_BENCH=0 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1 NAM_BENCH_ITCM=0 NAM_BENCH_FUSED=1 NAM_BENCH_SCHED=1 NAM_BENCH_PIPE=0 NAM_BENCH_FOLD=1 NAM_BENCH_T8=0 NAM_REAL_MODEL=0 U2_CPU_MHZ=240
nam_listen:
	+$(MAKE) cleans $(NAM_LISTEN_FLAGS)
	+$(MAKE) alls $(NAM_LISTEN_FLAGS)

nam_normal:
	+$(MAKE) cleans NAM_LISTEN=0 NAM_BENCH=0 U2_CPU_MHZ=240
	+$(MAKE) alls NAM_LISTEN=0 NAM_BENCH=0 U2_CPU_MHZ=240
