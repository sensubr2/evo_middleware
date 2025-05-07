# *  Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com *
TOPDIR=../../../..
include $(TOPDIR)/envir.mak

ifdef CONFIG_HOST_UTIL_DEVMON_SAMPLE
    C_OBJS += devmon_sample.$(OBJ_EXT)
endif

ifdef C_OBJS
    L_TARGET = port_common_host_util.$(LIB_EXT)
endif
	
include $(TOPDIR)/rules.mak

