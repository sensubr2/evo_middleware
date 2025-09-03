
COMPS_DIR = ../../../
TOOLCHAIN_DIR = $(COMPS_DIR)/../../../FUSIONOS/BLD_SAM_BCM_MIPS4K_LNUX_VIASAT_01/
#SHELL = "/bin/sh"

#LOCAL_HOST := $(shell ${/bin/uname -o})
LOCAL_HOST := "GNU/Linux"

ifneq ($(LOCAL_HOST),"Cygwin")
    #NDS_HOST=linux
    MGCC := $(TOOLCHAIN_DIR)/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_01/bin/mipsel-linux-uclibc-gcc
    COMP_INC := $(TOOLCHAIN_DIR)/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_01/mipsel-linux-uclibc/include/
    MLD := $(TOOLCHAIN_DIR)/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_01/bin/mipsel-linux-uclibc-ld
    MAR := $(TOOLCHAIN_DIR)/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_01/bin/mipsel-linux-uclibc-ar
    LIB_PATH := $(TOOLCHAIN_DIR)/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_01/mipsel-linux-uclibc/lib
endif
ifneq ($(LOCAL_HOST),"GNU/Linux")
    #NDS_HOST=win32;
    MGCC := $(TOOLCHAIN_DIR)/platform_cfg/win32/compiler/mips4k_gcc_x86_win32_01/bin/mipsel-linux-uclibc-gcc.exe
    COMP_INC := $(TOOLCHAIN_DIR)/platform_cfg/win32/compiler/mips4k_gcc_x86_win32_01/mipsel-linux-uclibc/include/
    MLD := $(TOOLCHAIN_DIR)/platform_cfg/win32/compiler/mips4k_gcc_x86_win32_01/bin/mipsel-linux-uclibc-ld.exe
    MAR := $(TOOLCHAIN_DIR)/platform_cfg/win32/compiler/mips4k_gcc_x86_win32_01/bin/mipsel-linux-uclibc-ar.exe
    LIB_PATH := $(TOOLCHAIN_DIR)/platform_cfg/win32/compiler/mips4k_gcc_x86_win32_01/mipsel-linux-uclibc/lib
endif

SOURCE:= xdvbci_resource.c  \
		 xdvbci_stubs.c		\
		 cdi_device.c


OBJECTS:= xdvbci_resource.o \
		  xdvbci_stubs.o	\
		  cdi_device.o

INCLUDES:= -I $(COMPS_DIR)/$(LIBRARIES_INCDIR_CDI) \
		 -I $(COMPS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap) \
		 -I $(COMPS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)      \
		-I ./inc/

LIBS:= $(LIB_PATH)/libc.a \
		$(LIB_PATH)/libpthread.a

.c.o:
	$(MGCC) -g -c $(INCLUDES) $(SOURCE)

all:$(OBJECTS)
	$(MAR) -q libresource.a $(OBJECTS)
	$(MGCC) -static -L ./ -lresource -lpthread -L ./ -lhumaxcistack -o ci_testapp

clean:
	rm -f *.o libresource.a ci_testapp


#dvbci:dvbciclean dvbciall dvbciinstall


