SRC_DIR=.
include rules.mk

NAM_TARGETS := nam_asm_dtcm nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm nam_normal nam_asm_dtcm_pipe nam_asm_dtcm_fold nam_asm_dtcm_pipe_fold
ifneq ($(filter $(NAM_TARGETS),$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error Select exactly one NAM build target)
endif
endif
.PHONY: $(NAM_TARGETS)

NAM_TEST_FUSED = 1
NAM_TEST_SCHED = 1
NAM_TEST_PIPE = 0
NAM_TEST_FOLD = 0
NAM_TEST_ITCM = 0
nam_asm_dtcm: NAM_TEST_FUSED = 0
nam_asm_dtcm: NAM_TEST_SCHED = 0
nam_asm_dtcm_sched_itcm: NAM_TEST_ITCM = 1
nam_asm_dtcm_pipe nam_asm_dtcm_pipe_fold: NAM_TEST_PIPE = 1
nam_asm_dtcm_fold nam_asm_dtcm_pipe_fold: NAM_TEST_FOLD = 1

NAM_TEST_FLAGS = NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1 NAM_BENCH_ITCM=$(NAM_TEST_ITCM) NAM_BENCH_FUSED=$(NAM_TEST_FUSED) NAM_BENCH_SCHED=$(NAM_TEST_SCHED) NAM_BENCH_PIPE=$(NAM_TEST_PIPE) NAM_BENCH_FOLD=$(NAM_TEST_FOLD) U2_CPU_MHZ=240
$(filter-out nam_normal,$(NAM_TARGETS)):
	+$(MAKE) cleans $(NAM_TEST_FLAGS)
	+$(MAKE) alls $(NAM_TEST_FLAGS)

nam_normal:
	+$(MAKE) cleans NAM_BENCH=0 U2_CPU_MHZ=240
	+$(MAKE) alls NAM_BENCH=0 U2_CPU_MHZ=240
