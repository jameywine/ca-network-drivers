D_DIR = ${ROOTDIR}
JOBS ?=4
includedir:=/usr/include
libdir:=/usr/lib

sinclude $(LINUX_CONFIG)

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
dir_ca_plat = ${CA_VER}/ca-plat-1.0-$(CA_TARGET)
else
dir_ca_plat = ${CA_VER}/ca-plat-1.0
endif

CA_R19=${USE_CA_07190}
ifeq ($(CA_R19), y)
dir_ca_plat = 1.0-r19/ca-plat-1.0
endif

D = $(D_DIR)/sysroot-destdir
S = $(shell pwd)/$(dir_ca_plat)
CFLAGS += -DRTK_MEM_CORRUPTTION_FIX
#G3/R0.5.6.0/g3-eng-major-image/g3-eng.major-image.R0.5.6.0.sdk/meta-oe-yocto-cortina/meta-ca/recipes-kernel/ca-plat
.DEFAULT_GOAL := all

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
#mkdir -p $(shell find ca-scfg-1.0 -type d | sed 's/ca-scfg-1.0/ca-scfg-1.0-77c/')
dest-dir = $(shell find ${CA_VER}/ca-plat-1.0 -type d | sed 's/ca-plat-1.0/ca-plat-1.0-$(CA_TARGET)/')
src-file = $(shell find ${CA_VER}/ca-plat-1.0 -type f \( -iname "*.c" -or -iname "*.h" -or -iname "*.txt" -or -iname "*.py" -or -iname "Makefile" -or -iname "Kbuild" \))
endif

module_do_compile:
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	for i in $(dest-dir); do \
		#echo "mkdir -p $$i"; \
		mkdir -p $$i; \
	done
	for i in $(src-file); do \
		#echo "ln -sf $(PWD)/ca-plat/$$i $$(echo $$i | sed 's/ca-plat-1.0/ca-plat-1.0-$(CA_TARGET)/')"; \
		ln -sf $(PWD)/ca-plat/$$i $$(echo $$i | sed 's/ca-plat-1.0/ca-plat-1.0-$(CA_TARGET)/'); \
	done
endif
	$(MAKEARCH) -j $(JOBS) -C $(dir_ca_plat) KERNEL_PATH=$(KERNEL_SRC)   \
                   KERNEL_VERSION=$(KERNEL_VERSION)    \
                   KBUILD_EXTRA_SYMBOLS="" \
                   modules

all: module_do_compile
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	$(MAKEARCH) -C $(S)/osal/osal/linux_user SUBDIRS="${S}" all
	$(MAKEARCH) -C $(dir_ca_plat)  module_headers_install DEST=${D}${includedir}/$(CA_TARGET)/module/ca-plat
	$(MAKEARCH) -C $(dir_ca_plat)  user_headers_install DEST=${D}${includedir}/$(CA_TARGET)/ca-plat
	$(MAKEARCH) -C $(dir_ca_plat)  iros_headers_install DEST=${D}${includedir}/$(CA_TARGET)/iros
	$(MAKEARCH) -C $(dir_ca_plat)  user_libraries_install DEST=${D}/${libdir}
	cp -f $(dir_ca_plat)/Module.symvers ${D}${includedir}/$(CA_TARGET)/module/ca-plat/ca-plat.symvers
else
	$(MAKEARCH) -C $(S)/osal/osal/linux_user SUBDIRS="${S}" all
	$(MAKEARCH) -C $(dir_ca_plat)  module_headers_install DEST=${D}${includedir}/module/ca-plat
	$(MAKEARCH) -C $(dir_ca_plat)  user_headers_install DEST=${D}${includedir}/ca-plat
	$(MAKEARCH) -C $(dir_ca_plat)  iros_headers_install DEST=${D}${includedir}/iros
	$(MAKEARCH) -C $(dir_ca_plat)  user_libraries_install DEST=${D}/${libdir}
	cp -f $(dir_ca_plat)/Module.symvers ${D}${includedir}/module/ca-plat/ca-plat.symvers
endif

clean:
	$(MAKE) -C $(dir_ca_plat)  clean || exit $?;
	@find ./ -name "*.d" -exec rm {} \;

modules_install:
	$(MAKEARCH) -C $(dir_ca_plat)  modules_install || exit $?;
