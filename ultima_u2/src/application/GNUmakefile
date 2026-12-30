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

CUSTOM_RM_FILES=$(OUT_DIR)/image.* nam/nam_a2lite.o nam/nam_a2lite.o.lst nam/nam_bench.o nam/nam_bench.o.lst







# Opt-in NAM kernel-only hardware benchmark (clean before changing flags).
NAM_BENCH ?= 0
NAM_BENCH_HISTORY_DTCM ?= 1
NAM_BENCH_ASM ?= 1
U2_CPU_MHZ ?= 240
NAM_FLAGS = -DU2_CPU_MHZ=$(U2_CPU_MHZ) -DU2_NAM_BENCH=$(NAM_BENCH) -DU2_NAM_HISTORY_DTCM=$(NAM_BENCH_HISTORY_DTCM) -DNAM_M7_ASM=$(NAM_BENCH_ASM)
CFLAGS += $(NAM_FLAGS)
CXXFLAGS += $(NAM_FLAGS)
nam/nam_a2lite.o: CFLAGS += -O2

# Do not compile the experimental engine at all in normal firmware builds.
ifeq ($(NAM_BENCH),0)
EXCLUDE_XSRCS += $(LIB_SRC_DIR)/nam/nam_a2lite.c $(LIB_SRC_DIR)/nam/nam_bench.c
endif
