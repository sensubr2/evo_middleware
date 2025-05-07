# *  Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com */
TOPDIR=..
include $(TOPDIR)/envir.mak

C_OBJS = test_main.$(OBJ_EXT)
C_INCLUDES += -I$(TOPDIR)/test

ifdef CONFIG_TEST_DICT
	C_OBJS += test_dict.$(OBJ_EXT)
endif

ifdef CONFIG_TEST_PORT
	SUBDIRS += port
endif

ifdef CONFIG_TEST_HCI
	SUBDIRS += hci
endif

ifdef CONFIG_TEST_MASS
	SUBDIRS += jmass
endif
	
ifdef CONFIG_TEST_CORE
	SUBDIRS += core
endif

ifdef CONFIG_TEST_UTIL
	SUBDIRS += util
endif

ifdef CONFIG_EM_FS_TEST
	SUBDIRS+=drv_fs
endif

ifdef CONFIG_HID_TEST
	SUBDIRS+=hid
endif

ifdef CONFIG_TEST_POWER
	SUBDIRS += power
endif

L_TARGET = test.$(LIB_EXT)

include $(TOPDIR)/rules.mak
