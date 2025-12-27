D_DIR = ${ROOTDIR}
includedir:=/usr/include
libdir:=/usr/lib

sinclude $(LINUX_CONFIG)

WORK_DIR=$(shell pwd)
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
dir_ca_package = ${CA_VER}/ca-network-engine-1.0-$(CA_TARGET)
else
dir_ca_package = ${CA_VER}/ca-network-engine-1.0
endif
D = $(D_DIR)/sysroot-destdir
SRC_PWD=$(WORK_DIR)/$(dir_ca_package)
CA_TARGET ?= g3
STAGING_KERNEL_BUILDDIR=$(KERNEL_SRC)
STAGING_INCDIR=$(D_DIR)/sysroot-destdir/usr/include
EXTRA_CFLAGS += -I$(CA_PLAT_DIR)
JOBS ?=4

#MODULE_EXTRA_CFLAGS = -I${STAGING_INCDIR}/module/ca-plat -I${STAGING_INCDIR}/module/ca-scfg -I${STAGING_INCDIR}/cortina-api
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
MODULE_EXTRA_CFLAGS = -I${SRC_PWD} -I${STAGING_INCDIR}/$(CA_TARGET)/module/ca-plat -I${STAGING_INCDIR}/$(CA_TARGET)/module -I${STAGING_INCDIR}/$(CA_TARGET)/cortina-api -I${STAGING_INCDIR}/$(CA_TARGET)/module/ca-scfg
else
MODULE_EXTRA_CFLAGS = -I${SRC_PWD} -I${STAGING_INCDIR}/module/ca-plat -I${STAGING_INCDIR}/module -I${STAGING_INCDIR}/cortina-api -I${STAGING_INCDIR}/module/ca-scfg
endif
MODULE_EXTRA_CFLAGS += -DRTK_MEM_CORRUPTTION_FIX -Wno-incompatible-pointer-types

ifdef CONFIG_ARCH_CORTINA_G3HGU
ifdef CONFIG_CORTINA_PON_MODE_DUAL
$(info ------ CONFIG_CORTINA_PON_MODE_DUAL ---)
CA_TARGET=g3hgu
endif
ifdef CONFIG_CORTINA_PON_MODE_GPON
$(info ------ CONFIG_CORTINA_PON_MODE_GPON ---)
CA_TARGET=g3hgu_gpon
endif
ifdef CONFIG_CORTINA_PON_MODE_EPON
$(info ------ CONFIG_CORTINA_PON_MODE_EPON ---)
CA_TARGET=g3hgu_epon
endif
$(info ------ ca-network-engine: CA_TARGET = $(CA_TARGET) ---)
endif

MAKEUSR = $(MAKEARCH) PWD=$(SRC_PWD)  -C $(dir_ca_package)
MAKEPACK = $(MAKEUSR) 

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
KBUILD_EXTRA_SYMBOLS=$(STAGING_INCDIR)/$(CA_TARGET)/module/ca-scfg/ca-scfg.symvers
KBUILD_EXTRA_SYMBOLS+=$(STAGING_INCDIR)/$(CA_TARGET)/module/ca-plat/ca-plat.symvers
else
KBUILD_EXTRA_SYMBOLS=$(STAGING_INCDIR)/module/ca-scfg/ca-scfg.symvers
KBUILD_EXTRA_SYMBOLS+=$(STAGING_INCDIR)/module/ca-plat/ca-plat.symvers
endif

.DEFAULT_GOAL := all

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
module_do_compile: do_configure
	$(MAKEPACK) -j $(JOBS)  KERNEL_SRC=$(KERNEL_SRC) KERNEL_PATH=$(KERNEL_SRC) KERNEL_VERSION=$(KERNEL_VERSION) \
	CA_PLAT_DIR=$(STAGING_INCDIR)/$(CA_TARGET)/module/ca-plat CA_SCFG_DIR=$(STAGING_INCDIR)/$(CA_TARGET)/module/ca-scfg EXTRA_CFLAGS='$(MODULE_EXTRA_CFLAGS)' modules 
else
module_do_compile: do_configure
	$(MAKEPACK) -j $(JOBS)  KERNEL_SRC=$(KERNEL_SRC) KERNEL_PATH=$(KERNEL_SRC) KERNEL_VERSION=$(KERNEL_VERSION) \
	CA_PLAT_DIR=$(STAGING_INCDIR)/module/ca-plat CA_SCFG_DIR=$(STAGING_INCDIR)/module/ca-scfg EXTRA_CFLAGS='$(MODULE_EXTRA_CFLAGS)' modules 
endif

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
#mkdir -p $(shell find ca-scfg-1.0 -type d | sed 's/ca-scfg-1.0/ca-scfg-1.0-77c/')
dest-dir = $(shell find ${CA_VER}/ca-network-engine-1.0 -type d | sed 's/ca-network-engine-1.0/ca-network-engine-1.0-$(CA_TARGET)/')
src-file = $(shell find ${CA_VER}/ca-network-engine-1.0 -type f \( -iname "*.c" -or -iname "*.h" -or -iname "*.txt" -or -iname "*.py" -or -iname "Makefile" -or -iname "Kbuild" -or -iname "*.mk" -or -iname "Kconfig" -or -iname "*_defconfig" \))
endif

do_configure:
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	for i in $(dest-dir); do \
		#echo "mkdir -p $$i"; \
		mkdir -p $$i; \
	done
	for i in $(src-file); do \
		#echo "ln -sf $(PWD)/ca-network-engine/$$i $$(echo $$i | sed 's/ca-network-engine-1.0/ca-network-engine-1.0-$(CA_TARGET)/')"; \
		ln -sf $(PWD)/ca-network-engine/$$i $$(echo $$i | sed 's/ca-network-engine-1.0/ca-network-engine-1.0-$(CA_TARGET)/'); \
	done
	ln -sf aal ${CA_VER}/ca-network-engine-1.0-$(CA_TARGET)/aal-gen1
	ln -sf ni-drv ${CA_VER}/ca-network-engine-1.0-$(CA_TARGET)/ni-drv-gen1
endif
	$(MAKEUSR)  KERNEL_SRC=$(KERNEL_SRC) $(CA_TARGET)_defconfig

all: 
	@echo "--------- Package : $(dir_ca_package) ---------------"
	$(MAKEARCH) module_do_compile
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	mkdir -p ${D}/${includedir}/$(CA_TARGET)
	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/$(CA_TARGET)/module/ca-ne module_headers_install

	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/$(CA_TARGET)/cortina-api user_headers_install

#	mkdir -p ${D}/usr/include/iros
	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/$(CA_TARGET)/iros iros_headers_install

#	mkdir -p ${D}/usr/include/cli
	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/$(CA_TARGET)/cli cli_headers_install

	cp -f $(dir_ca_package)/Module.symvers ${D}/usr/include/$(CA_TARGET)/module/ca-ne/ca-ne.symvers
else
	mkdir -p ${D}/${includedir}
	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/module/ca-ne module_headers_install

	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/cortina-api user_headers_install

#	mkdir -p ${D}/usr/include/iros
	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/iros iros_headers_install

#	mkdir -p ${D}/usr/include/cli
	$(MAKEUSR)  KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} DEST=${D}/usr/include/cli cli_headers_install

	cp -f $(dir_ca_package)/Module.symvers ${D}/usr/include/module/ca-ne/ca-ne.symvers
endif

clean:
	$(MAKEUSR)   KERNEL_SRC=${STAGING_KERNEL_BUILDDIR} distclean 
	rm -rf $(dir_ca_package)/include/generated
	rm -rf $(dir_ca_package)/include/config

modules_install:
	$(MAKEPACK)  modules_install || exit $?; \

