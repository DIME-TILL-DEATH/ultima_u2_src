SRC_DIR=.
include rules.mk

# Each mode cleans with NAM sources included, then builds sequentially.
# All modes share the ordinary output paths; invoke only one goal per build.
NAM_TARGETS := nam_asm_dtcm nam_asm_dtcm_fused nam_asm_dtcm_fused_264 nam_normal nam_asm_dtcm_fused_itcm nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm
ifneq ($(filter $(NAM_TARGETS),$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error Select exactly one NAM build target)
endif
endif
.PHONY: $(NAM_TARGETS)

# Reference, fused and scheduled FP32 engines. All data stay in DTCM.
# ITCM is explicitly copied and checked by the isolated benchmark.
NAM_TEST_ITCM = 0
NAM_TEST_SCHED = 0
nam_asm_dtcm_fused_itcm nam_asm_dtcm_sched_itcm: NAM_TEST_ITCM = 1
nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm: NAM_TEST_SCHED = 1
nam_asm_dtcm: NAM_TEST_FUSED = 0
nam_asm_dtcm_fused nam_asm_dtcm_fused_264 nam_asm_dtcm_fused_itcm nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm: NAM_TEST_FUSED = 1
nam_asm_dtcm nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm: NAM_TEST_MHZ = 240
nam_asm_dtcm_fused_264: NAM_TEST_MHZ = 264

nam_asm_dtcm nam_asm_dtcm_fused nam_asm_dtcm_fused_264 nam_asm_dtcm_fused_itcm nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm:
	+$(MAKE) cleans NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1 NAM_BENCH_ITCM=$(NAM_TEST_ITCM) NAM_BENCH_SCHED=$(NAM_TEST_SCHED) NAM_BENCH_FUSED=$(NAM_TEST_FUSED) U2_CPU_MHZ=$(NAM_TEST_MHZ)
	+$(MAKE) alls NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1 NAM_BENCH_ITCM=$(NAM_TEST_ITCM) NAM_BENCH_SCHED=$(NAM_TEST_SCHED) NAM_BENCH_FUSED=$(NAM_TEST_FUSED) U2_CPU_MHZ=$(NAM_TEST_MHZ)

nam_normal:
	+$(MAKE) cleans NAM_BENCH=0 U2_CPU_MHZ=240
	+$(MAKE) alls NAM_BENCH=0 U2_CPU_MHZ=240
