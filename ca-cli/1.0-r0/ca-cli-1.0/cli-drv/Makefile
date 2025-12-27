
files:=$(wildcard $(src)/*.c $(src)/generate/*.c)
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
cli-drv-$(CA_TARGET)-objs := $(patsubst $(src)/%.c,%.o,$(files))
obj-m := cli-drv-$(CA_TARGET).o
else
cli-drv-objs := $(patsubst $(src)/%.c,%.o,$(files))
obj-m := cli-drv.o
endif

ccflags-y += \
-DCLI_KERNEL_SPACE \
-DCLI_OS_LINUX \
-D__LITTLE_ENDIAN__ \
-I$(src)/../include \
-I$(src) \
-I$(AAL_H_DIR)\
-I$(AAL_H_DIR)/include
