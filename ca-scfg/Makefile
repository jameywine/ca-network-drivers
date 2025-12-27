D_DIR = ${ROOTDIR}
includedir:=/usr/include
libdir:=/usr/lib

sinclude $(LINUX_CONFIG)

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
dir_ca_package = ${CA_VER}/ca-scfg-1.0-$(CA_TARGET)
else
dir_ca_package = ${CA_VER}/ca-scfg-1.0
endif

CA_R19=${USE_CA_07190}
ifeq ($(CA_R19), y)
dir_ca_package = 1.0-r19/ca-scfg-1.0
endif

D = $(D_DIR)/sysroot-destdir
CA_TARGET ?= g3

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
CA_PLAT_DIR=$(D_DIR)/sysroot-destdir/usr/include/$(CA_TARGET)/module/ca-plat
else
CA_PLAT_DIR=$(D_DIR)/sysroot-destdir/usr/include/module/ca-plat
endif
STAGING_INCDIR=$(D_DIR)/sysroot-destdir/usr/include
export CA_PLAT_DIR
EXTRA_CFLAGS += -I$(CA_PLAT_DIR) -DRTK_MEM_CORRUPTTION_FIX

ifdef CONFIG_ARCH_CORTINA_G3HGU
ifdef CONFIG_CORTINA_PON_MODE_DUAL
$(info ------ CONFIG_CORTINA_PON_MODE_DUAL ---)
CA_TARGET = g3hgu
endif
ifdef CONFIG_CORTINA_PON_MODE_GPON
$(info ------ CONFIG_CORTINA_PON_MODE_GPON ---)
CA_TARGET = g3hgu_gpon
endif
ifdef CONFIG_CORTINA_PON_MODE_EPON
$(info ------ CONFIG_CORTINA_PON_MODE_EPON ---)
CA_TARGET = g3hgu_epon
endif
$(info CA_TARGET = $(CA_TARGET))
endif #end for CONFIG_ARCH_CORTINA_G3HGU

ifeq ($(CA_TARGET), 77c)
ifdef CONFIG_CORTINA_BOARD_FPGA
TARGET = 77c_fpga
endif
$(info CA_TARGET = $(CA_TARGET))
endif #end for CONFIG_ARCH_REALTEK_TAURUS

TARGET?=$(CA_TARGET)

MAKEPACK = $(MAKEARCH) 

.DEFAULT_GOAL := all

$(info ----------------[scfg] CA_TARGET=$(CA_TARGET) TARGET=${TARGET}--------------------------)

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
#mkdir -p $(shell find ca-scfg-1.0 -type d | sed 's/ca-scfg-1.0/ca-scfg-1.0-77c/')
dest-dir = $(shell find ${CA_VER}/ca-scfg-1.0 -type d | sed 's/ca-scfg-1.0/ca-scfg-1.0-$(CA_TARGET)/')
src-file = $(shell find ${CA_VER}/ca-scfg-1.0 -type f ! -name scfg_defs.h ! -name cfg_array.c ! -name *.mod.c \( -iname "*.c" -or -iname "*.h" -or -iname "*.txt" -or -iname "*.py" -or -iname "Makefile" -or -iname "Kbuild" \))
endif

configure:
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	for i in $(dest-dir); do \
		#echo "mkdir -p $$i"; \
		mkdir -p $$i; \
	done
	for i in $(src-file); do \
		#echo "ln -sf $(PWD)/ca-scfg/$$i $$(echo $$i | sed 's/ca-scfg-1.0/ca-scfg-1.0-$(CA_TARGET)/')"; \
		ln -sf $(PWD)/ca-scfg/$$i $$(echo $$i | sed 's/ca-scfg-1.0/ca-scfg-1.0-$(CA_TARGET)/'); \
	done
endif
	$(MAKEPACK) -C $(dir_ca_package) KERNEL_PATH=$(KERNEL_SRC)  configure TARGET=${TARGET}

module_do_compile: configure
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	$(MAKEPACK) -C $(dir_ca_package) KERNEL_PATH=$(KERNEL_SRC)   \
                   KERNEL_VERSION=$(KERNEL_VERSION)    \
                   KBUILD_EXTRA_SYMBOLS="${D}${includedir}/$(CA_TARGET)/module/ca-plat/ca-plat.symvers" \
                   EXTRA_CFLAGS='$(EXTRA_CFLAGS)'
else
	$(MAKEPACK) -C $(dir_ca_package) KERNEL_PATH=$(KERNEL_SRC)   \
                   KERNEL_VERSION=$(KERNEL_VERSION)    \
                   KBUILD_EXTRA_SYMBOLS="${D}${includedir}/module/ca-plat/ca-plat.symvers" \
                   EXTRA_CFLAGS='$(EXTRA_CFLAGS)'
endif


all:
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	@echo "--------- Package : $(dir_ca_package) ---------------"
	$(MAKEARCH) module_do_compile
	$(MAKEPACK) -C $(dir_ca_package) module_headers_install DEST=${D}${includedir}/$(CA_TARGET)/module/ca-scfg
	$(MAKEPACK) -C $(dir_ca_package) user_headers_install DEST=${D}${includedir}/$(CA_TARGET)/ca-scfg
	$(MAKEPACK) -C $(dir_ca_package) config_install TARGET=${CA_TARGET} DEST=${D}/etc/$(CA_TARGET)
else
	$(MAKEARCH) module_do_compile
#	$(MAKEPACK) -C $(dir_ca_package)  all || exit $?
	$(MAKEPACK) -C $(dir_ca_package) module_headers_install DEST=${D}${includedir}/module/ca-scfg
	$(MAKEPACK) -C $(dir_ca_package) user_headers_install DEST=${D}${includedir}/ca-scfg
	$(MAKEPACK) -C $(dir_ca_package) iros_headers_install DEST=${D}${includedir}/iros
	$(MAKEPACK) -C $(dir_ca_package) config_install TARGET=${CA_TARGET} DEST=${D}/etc
endif
   

clean:
	$(MAKEPACK) -C $(dir_ca_package) clean || exit $?; \

modules_install:
	$(MAKEPACK) -C $(dir_ca_package) modules_install || exit $?; \

