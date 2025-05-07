# *  Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com *
TOPDIR=../../../..
include $(TOPDIR)/envir.mak

ifdef CONFIG_EM_FS
	C_OBJS += fs_segger_app.$(OBJ_EXT)
	C_INCLUDES += -I$(SEGGER_ROOT) -I$(SEGGER_ROOT)/FS/API \
        	    -I$(SEGGER_ROOT)/FS/FSL/FAT \
	            -I$(SEGGER_ROOT)/FS \
		    -I$(SEGGER_ROOT)/Config \
		    -I$(SEGGER_ROOT)/System/FS_X \
		    -I$(SEGGER_ROOT)/FS/LBL 
endif

ifdef CONFIG_MASS_TEST_APP
	C_OBJS += mass_test_app.$(OBJ_EXT)
endif

ifdef CONFIG_MASS_EMPTY_APP
	C_OBJS += mass_empty_app.$(OBJ_EXT)
endif

ifdef C_OBJS
	L_TARGET = host_mass_app.$(LIB_EXT)
endif

include $(TOPDIR)/rules.mak
