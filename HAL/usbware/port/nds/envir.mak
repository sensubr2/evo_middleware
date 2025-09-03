#*  Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com *
include $(TOPDIR)/port/$(CONFIG_PORT)/$(CONFIG_EXPORTS_FILE)
export DEBUG=1

OBJ_EXT = o
LIB_EXT = a
MODULE_EXT = .a
LD_OUT_FLAG = -EL -r -o
AR_OUT_FLAG = $(LD_OUT_FLAG)
L_FLAGS = $(AR_FLAGS)

C_FLAGS = -c -g -c -DNDS -DUSE_KERNEL_HEADERS=0 -D_KERNEL -D__FreeBSD__ \
        -DUSB_USE_SOFTINTR -DUPACKED -c \
		-EL -Ttext=80001000 \
		-mcpu=4kc -mips32 -msoft-float 	\
		'-Afloat(soft)' \
		-mno-check-zero-division -DBRCM_FLASH=1 -DLANGUAGE_C \
		-DR4000 -D_CC3	\
		-D_C_STRUCT_ -DSTACK_ADRS=0x84000000 \
		-DCHIP=BCM503_32 -DSDE_05_03 -DBCM7454 -DTRECK_USED

ifdef DEBUG
	C_FLAGS += -g -DDEBUG -DUSB_DEBUG -DNDS_DEBUG
else
	C_FLAGS += -O2
endif

