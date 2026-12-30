# Explicit targets for Eclipse CDT / command-line builds.
.DEFAULT_GOAL := alls
NAM_TARGETS := nam_asm_dtcm nam_asm_dtcm_sched nam_asm_dtcm_sched_itcm nam_asm_dtcm_fold nam_real_clean nam_real_crunch nam_real_highgain nam_listen nam_normal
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
