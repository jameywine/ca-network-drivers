sinclude $(LINUX_CONFIG)

SRC_DIR:=`pwd`

all: modules
modules modules_install clean:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC_DIR) $@

module_headers_install:
	-mkdir -p ${DEST}
	cp inc/*.h ${DEST}
	cp osal/include/*.h ${DEST}
	cp osal/osal/linux_kernel/*.h  ${DEST}
	cp peri/peri.h ${DEST}
	cp event/*.h ${DEST}
	cp log/*.h ${DEST}

user_headers_install:
	-mkdir -p ${DEST}
	cp inc/*.h ${DEST}
	cp osal/include/*.h ${DEST}
	cp osal/osal/linux_user/*.h ${DEST}
	cp peri/peri.h ${DEST}
	cp event/*.h ${DEST}
	cp log/*.h ${DEST}

user_libraries_install:
	-mkdir -p ${DEST}
ifeq ($(CONFIG_CA8277B_SERIES)_$(CONFIG_RTL8277C_SERIES),y_y)
	cp osal/osal/linux_user/libca-plat-user-$(CA_TARGET).so ${DEST}
else
	cp osal/osal/linux_user/libca-plat-user.so ${DEST}
endif

iros_headers_install:
	-mkdir -p ${DEST}
	cp peri/peri.h ${DEST}

.PHONY: all modules modules_install clean
