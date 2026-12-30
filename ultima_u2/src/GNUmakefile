SRC_DIR=.
include rules.mk

# Each mode cleans with NAM sources included, then builds sequentially.
# All modes share the ordinary output paths; invoke only one goal per build.
NAM_TARGETS := nam_asm_dtcm nam_asm_sram nam_c_dtcm nam_asm_dtcm_264 nam_asm_sram_264 nam_c_dtcm_264 nam_normal nam_asm_dtcm_itcm nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm
ifneq ($(filter $(NAM_TARGETS),$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error Select exactly one NAM build target)
endif
endif
.PHONY: $(NAM_TARGETS)

NAM_TEST_ITCM = 0
NAM_TEST_FUSED = 0

nam_asm_dtcm_itcm nam_asm_dtcm_fused_itcm: NAM_TEST_ITCM = 1
nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm: NAM_TEST_FUSED = 1

nam_asm_dtcm nam_asm_dtcm_264 nam_asm_dtcm_itcm nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm: NAM_TEST_ASM = 1
nam_asm_dtcm nam_asm_dtcm_264 nam_asm_dtcm_itcm nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm: NAM_TEST_HISTORY = 1
nam_asm_sram nam_asm_sram_264: NAM_TEST_ASM = 1
nam_asm_sram nam_asm_sram_264: NAM_TEST_HISTORY = 0
nam_c_dtcm nam_c_dtcm_264: NAM_TEST_ASM = 0
nam_c_dtcm nam_c_dtcm_264: NAM_TEST_HISTORY = 1

nam_asm_dtcm nam_asm_sram nam_c_dtcm nam_asm_dtcm_itcm nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm: NAM_TEST_MHZ = 240
nam_asm_dtcm_264 nam_asm_sram_264 nam_c_dtcm_264: NAM_TEST_MHZ = 264

nam_asm_dtcm nam_asm_sram nam_c_dtcm nam_asm_dtcm_264 nam_asm_sram_264 nam_c_dtcm_264 nam_asm_dtcm_itcm nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm:
	+$(MAKE) cleans NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=$(NAM_TEST_HISTORY) NAM_BENCH_ASM=$(NAM_TEST_ASM) NAM_BENCH_ITCM=$(NAM_TEST_ITCM) NAM_BENCH_FUSED=$(NAM_TEST_FUSED) U2_CPU_MHZ=$(NAM_TEST_MHZ)
	+$(MAKE) alls NAM_BENCH=1 NAM_BENCH_HISTORY_DTCM=$(NAM_TEST_HISTORY) NAM_BENCH_ASM=$(NAM_TEST_ASM) NAM_BENCH_ITCM=$(NAM_TEST_ITCM) NAM_BENCH_FUSED=$(NAM_TEST_FUSED) U2_CPU_MHZ=$(NAM_TEST_MHZ)

nam_normal:
	+$(MAKE) cleans NAM_BENCH=0 U2_CPU_MHZ=240
	+$(MAKE) alls NAM_BENCH=0 U2_CPU_MHZ=240
