# Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com
TOPDIR=../../../..

include $(TOPDIR)/envir.mak

ifdef CONFIG_JHOST_WIFI_APP
C_OBJS += wifi_app.$(OBJ_EXT)
endif

ifdef C_OBJS
L_TARGET = host_wifi_app.$(LIB_EXT)
endif

include $(TOPDIR)/rules.mak
