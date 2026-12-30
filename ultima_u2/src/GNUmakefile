SRC_DIR=.
include rules.mk

# Each mode cleans with NAM sources included, then builds sequentially.
# All modes share the ordinary output paths; invoke only one goal per build.
NAM_TARGETS := nam_asm_dtcm nam_asm_dtcm_fused nam_asm_dtcm_fused_264 nam_normal
ifneq ($(filter $(NAM_TARGETS),$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error Select exactly one NAM build target)
endif
endif
.PHONY: $(NAM_TARGETS)

# Reference and selected FP32 fused engine. ITCM is disabled pending
# startup/section-copy investigation. All data stay in DTCM.
nam_asm_dtcm: NAM_TEST_FUSED = 0
nam_asm_dtcm_fused nam_asm_dtcm_fused_264: NAM_TEST_FUSED = 1
nam_asm_dtcm nam_asm_dtcm_fused: NAM_TEST_MHZ = 240
nam_asm_dtcm_fused_264: NAM_TEST_MHZ = 264

nam_asm_dtcm nam_asm_dtcm_fused nam_asm_dtcm_fused_264:
	+$(MAKE) cleans NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1 NAM_BENCH_ITCM=0 NAM_BENCH_FUSED=$(NAM_TEST_FUSED) U2_CPU_MHZ=$(NAM_TEST_MHZ)
	+$(MAKE) alls NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=1 NAM_BENCH_ASM=1 NAM_BENCH_ITCM=0 NAM_BENCH_FUSED=$(NAM_TEST_FUSED) U2_CPU_MHZ=$(NAM_TEST_MHZ)

nam_normal:
	+$(MAKE) cleans NAM_BENCH=0 U2_CPU_MHZ=240
	+$(MAKE) alls NAM_BENCH=0 U2_CPU_MHZ=240
