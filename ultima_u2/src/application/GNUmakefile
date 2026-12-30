# Select sources before SDK rules expand link prerequisites.
# The benchmark is a standalone application: no legacy ISR, effect buffers
# or global constructors. Keep SDK startup and runtime libraries unchanged.
NAM_BENCH ?= 0
NAM_LISTEN ?= 0
ifeq ($(NAM_LISTEN),1)
ifneq ($(NAM_BENCH),0)
$(error NAM_LISTEN and NAM_BENCH are mutually exclusive)
endif
override ASSRCS :=
override CSRCS = $(addprefix $(LIB_SRC_DIR)/,nam/nam_a2lite.c)
override CXXSRCS = $(addprefix $(LIB_SRC_DIR)/,nam/nam_listen.cc stdimpl.cc)
override FSRCS :=
override DATASRCS :=
else ifeq ($(NAM_BENCH),1)
override ASSRCS :=
override CSRCS = $(addprefix $(LIB_SRC_DIR)/,nam/nam_a2lite.c nam/nam_bench.c)
override CXXSRCS = $(addprefix $(LIB_SRC_DIR)/,main.cc stdimpl.cc)
override FSRCS :=
override DATASRCS :=
else
# Preserve the SDK exclusion list and omit experimental sources.
override EXCLUDE_XSRCS = $(addprefix $(LIB_SRC_DIR)/,$(call get_excludes,$(STM32_CHIP_FAMILY_CODE)) nam/nam_a2lite.c nam/nam_bench.c nam/nam_listen.cc)
endif

include $(SRC_DIR)/rules.mk

LIB_FLAGS=	-I./ \
			-I$(SRC_DIR)/include \
			-I$(STM32_CRT2_SRC_DIR)	\
        	-I$(KLIBC_SRC_DIR) \
        	-I$(MMGR_SRC_DIR) \
            -I$(FREERTOS_KERNEL_SRC_DIR)/include \
            -I$(FREERTOS_PORTABLE_SRC_DIR) \
            -I$(LED_SRC_DIR) \
            -I$(DEVICES_SRC_DIR) \
            -I$(FATFS_SRC_DIR) \
            -I$(SRC_DIR)/libdisplay \
            -I$(SRC_DIR)/libusb \
            -I$(SRC_DIR)/libusb/usbdev/core \
            -I$(SRC_DIR)/libusb/usbdev/class/msc \
            -I$(SRC_DIR)/libst_dsp \
			$(APP_DEFS) \
			$(HARDWARE_DEFS) \
			$(FREERTOS_DEFS)

CXXFLAGS += $(LIB_FLAGS)
CFLAGS += $(LIB_FLAGS)

LIBS =

CUSTOM_RM_FILES=$(OUT_DIR)/image.* nam/nam_a2lite.o nam/nam_a2lite.o.lst nam/nam_bench.o nam/nam_bench.o.lst nam/nam_listen.o nam/nam_listen.o.lst







# Opt-in NAM kernel-only hardware benchmark (clean before changing flags).
NAM_BENCH_HISTORY_DTCM ?= 1
NAM_BENCH_ASM ?= 1
NAM_BENCH_ITCM ?= 0
NAM_BENCH_FUSED ?= 1
NAM_BENCH_SCHED ?= 1
NAM_BENCH_PIPE ?= 0
NAM_BENCH_FOLD ?= 1
NAM_BENCH_T8 ?= 0
NAM_REAL_MODEL ?= 0
U2_CPU_MHZ ?= 240
NAM_FLAGS = -DU2_CPU_MHZ=$(U2_CPU_MHZ) -DU2_NAM_BENCH=$(NAM_BENCH) -DU2_NAM_LISTEN=$(NAM_LISTEN) -DU2_NAM_HISTORY_DTCM=$(NAM_BENCH_HISTORY_DTCM) -DNAM_M7_ASM=$(NAM_BENCH_ASM) -DNAM_U2_ITCM=$(NAM_BENCH_ITCM) -DNAM_U2_FUSED=$(NAM_BENCH_FUSED) -DNAM_U2_SCHED=$(NAM_BENCH_SCHED) -DNAM_U2_PIPE=$(NAM_BENCH_PIPE) -DNAM_U2_FOLD=$(NAM_BENCH_FOLD) -DNAM_U2_T8=$(NAM_BENCH_T8) -DNAM_REAL_MODEL=$(NAM_REAL_MODEL)
CFLAGS += $(NAM_FLAGS)
CXXFLAGS += $(NAM_FLAGS)
nam/nam_a2lite.o: CFLAGS += -O2

