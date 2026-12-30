# Explicit targets for Eclipse CDT / command-line builds.
.DEFAULT_GOAL := alls
NAM_TARGETS := nam_asm_dtcm nam_asm_sram nam_c_dtcm nam_asm_dtcm_264 nam_asm_sram_264 nam_c_dtcm_264 nam_normal nam_asm_dtcm_itcm nam_asm_dtcm_fused nam_asm_dtcm_fused_itcm
ifneq ($(filter $(NAM_TARGETS),$(MAKECMDGOALS)),)
ifneq ($(words $(MAKECMDGOALS)),1)
$(error Select exactly one NAM build target)
endif
endif
.PHONY: alls cleans $(NAM_TARGETS)
alls cleans $(NAM_TARGETS):
	+$(MAKE) -C src $@

%:
	+$(MAKE) -C src $@
