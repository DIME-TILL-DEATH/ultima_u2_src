LIBNAME = libusb

include $(SRC_DIR)/rules.mk

CFLAGS += -I$(SRC_DIR)/libusb \
    -I$(SRC_DIR)/include \
    -I$(FREERTOS_KERNEL_SRC_DIR)/include \
    -I$(FREERTOS_PORTABLE_SRC_DIR) \
    $(HARDWARE_DEFS) $(FREERTOS_DEFS) $(MEM_POOLS_DEFS)
