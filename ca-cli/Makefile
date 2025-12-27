D_DIR = ${ROOTDIR}
includedir:=/usr/include
libdir:=/usr/lib
JOBS ?=4

sinclude $(LINUX_CONFIG)

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
dir_ca_package = ${CA_VER}/ca-cli-$(CA_MAIN_VER)-$(CA_TARGET)
else
dir_ca_package = ${CA_VER}/ca-cli-$(CA_MAIN_VER)
endif

CA_R19=${USE_CA_07190}
ifeq ($(CA_R19), y)
dir_ca_package = 1.0-r19/ca-cli-1.0
endif


S = $(dir_ca_package)
D = $(D_DIR)/sysroot-destdir
CA_TARGET ?= g3
#CFLAGS += -L$(D)/$(libdir)
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
CA_PLAT_DIR=$(D_DIR)/sysroot-destdir/usr/include/$(CA_TARGET)/module/ca-plat
CA_PLAT_USRDIR=$(D_DIR)/sysroot-destdir/usr/include/$(CA_TARGET)/ca-plat
STAGING_INCDIR=$(D_DIR)/sysroot-destdir/usr/include/$(CA_TARGET)
else
CA_PLAT_DIR=$(D_DIR)/sysroot-destdir/usr/include/module/ca-plat
CA_PLAT_USRDIR=$(D_DIR)/sysroot-destdir/usr/include/ca-plat
STAGING_INCDIR=$(D_DIR)/sysroot-destdir/usr/include
endif
STAGING_KERNEL_DIR=$(KERNEL_DIR)
export CA_PLAT_DIR
EXTRA_CFLAGS += -I$(CA_PLAT_USRDIR) -DRTK_MEM_CORRUPTTION_FIX
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
EXTRA_LDFLAGS = -L$(D)/$(libdir) -lca-plat-user-$(CA_TARGET) -lrt -lpthread  -shared-libgcc
else
EXTRA_LDFLAGS = -L$(D)/$(libdir) -lca-plat-user -lrt -lpthread  -shared-libgcc
endif
#LDFLAGS += -L$(D)/$(libdir)
#export LDFLAGS EXTRA_CFLAGS
#G3/R0.5.6.0/g3-eng-major-image/g3-eng.major-image.R0.5.6.0.sdk/meta-oe-yocto-cortina/meta-ca/recipes-kernel/ca-cli
#MAKE_TARGETS = OSAL_DIR=${STAGING_INCDIR} OSAL_KDIR=${STAGING_INCDIR}/module/ca-plat AAL_H_DIR=${STAGING_INCDIR}/cli modules

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
ifeq ($(CA_TARGET), venus)
EXTRA_ONE_IMAGE_CFLAGS = -DONE_IMAGE_VENUS -DCONFIG_CA8277B_SERIES -DCONFIG_RTL8277C_SERIES
endif

ifeq ($(CA_TARGET), 77c)
EXTRA_ONE_IMAGE_CFLAGS = -DONE_IMAGE_77C -DCONFIG_CA8277B_SERIES -DCONFIG_RTL8277C_SERIES
endif
endif


MAKEPACK = $(MAKEARCH) $(MAKE_TARGETS)
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
KBUILD_EXTRA_SYMBOLS=$(STAGING_INCDIR)/$(CA_TARGET)/module/ca-plat/ca-plat.symvers
KBUILD_EXTRA_SYMBOLS+=$(STAGING_INCDIR)/$(CA_TARGET)/module/ca-ne/ca-ne.symvers
else
KBUILD_EXTRA_SYMBOLS=$(STAGING_INCDIR)/module/ca-plat/ca-plat.symvers
KBUILD_EXTRA_SYMBOLS+=$(STAGING_INCDIR)/module/ca-ne/ca-ne.symvers
endif

.DEFAULT_GOAL := all

.PHONY: install

ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
#mkdir -p $(shell find ca-scfg-1.0 -type d | sed 's/ca-scfg-1.0/ca-scfg-1.0-77c/')
dest-dir = $(shell find ${CA_VER}/ca-cli-1.0 -type d ! -path */generate ! -path */.tmp_versions ! -path *.output | sed 's/ca-cli-1.0/ca-cli-1.0-$(CA_TARGET)/')
src-file = $(shell find ${CA_VER}/ca-cli-1.0 -type f ! -path */generate/* ! -path */.output/* \( -iname "*.c" -or -iname "*.h" -or -iname "*.txt" -or -iname "*.py" -or -iname "Makefile" -or -iname "Kbuild" -or -iname "*.mk" -or -iname "Kconfig" -or -iname "*_defconfig" \))
endif

do_compile:
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	for i in $(dest-dir); do \
		#echo "mkdir -p $$i"; \
		mkdir -p $$i; \
	done
	for i in $(src-file); do \
		#echo "ln -sf $(PWD)/ca-cli/$$i $$(echo $$i | sed 's/ca-cli-1.0/ca-cli-1.0-$(CA_TARGET)/')"; \
		ln -sf $(PWD)/ca-cli/$$i $$(echo $$i | sed 's/ca-cli-1.0/ca-cli-1.0-$(CA_TARGET)/'); \
	done
endif
	$(MAKEARCH) -j $(JOBS) -C ${S} KERNEL_SRC=${STAGING_KERNEL_DIR}  EXTRA_CFLAGS='${EXTRA_CFLAGS}' \
	EXTRA_LDFLAGS='${EXTRA_LDFLAGS}' \
	AAL_H_DIR=${STAGING_INCDIR}/cli  user_app

module_do_compile:
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	$(MAKEARCH) -j $(JOBS) -C ${S}  KERNEL_SRC=${STAGING_KERNEL_DIR} KERNEL_PATH=${STAGING_KERNEL_DIR}   \
	KERNEL_VERSION=${KERNEL_VERSION} EXTRA_CFLAGS='${EXTRA_ONE_IMAGE_CFLAGS} -I$(CA_PLAT_DIR)'  AAL_H_DIR=${STAGING_INCDIR}/cli modules
else
	$(MAKEARCH) -j $(JOBS) -C ${S}  KERNEL_SRC=${STAGING_KERNEL_DIR} KERNEL_PATH=${STAGING_KERNEL_DIR}   \
	KERNEL_VERSION=${KERNEL_VERSION} EXTRA_CFLAGS='-I$(CA_PLAT_DIR)'  AAL_H_DIR=${STAGING_INCDIR}/cli modules
endif

all:
	@echo "--------- Package : $(dir_ca_package) ---------------"
	$(MAKE) do_compile
	@echo "--------- module_do_compile ---------------"
	$(MAKE) module_do_compile
	$(MAKEARCH) install
	

install:
	mkdir -p ${D}/usr/bin
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	cp ${S}/app-cli/app-cli-$(CA_TARGET)  ${D}/usr/bin
	mkdir -p ${D}${includedir}/$(CA_TARGET)
	cp ${S}/include/cli_api.h ${D}${includedir}/$(CA_TARGET)
	cp ${S}/include/cli_cmn.h ${D}${includedir}/$(CA_TARGET)
	cp ${S}/include/cli_product.h ${D}${includedir}/$(CA_TARGET)
	mkdir -p ${D}${libdir}
	cp ${S}/app-cli/libca-cli-$(CA_TARGET).so ${D}${libdir}
else
	cp ${S}/app-cli/app-cli  ${D}/usr/bin
	mkdir -p ${D}${includedir}
	cp ${S}/include/cli_api.h ${D}${includedir}
	cp ${S}/include/cli_cmn.h ${D}${includedir}
	cp ${S}/include/cli_product.h ${D}${includedir}
	mkdir -p ${D}${libdir}
	cp ${S}/app-cli/libca-cli.so ${D}${libdir}
endif

clean:
	$(MAKE) -C $(dir_ca_package) clean || exit $?; \

modules_install:
	$(MAKEPACK) -C $(dir_ca_package) modules_install || exit $?; \

