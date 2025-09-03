# *  Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com *
include $(TOPDIR)/config/config.mak

OUTPUTDIR=$(TOPDIR)/libs
CREATE_DIRS=$(OUTPUTDIR)

C_INCLUDES = -I$(TOPDIR) -I$(TOPDIR)/include -I$(TOPDIR)/include/port \
	     -I$(TOPDIR)/include/port/device \
	     -I$(TOPDIR)/include/port/host \
	     -I$(TOPDIR)/include/port/otg

CPP_INCLUDES = $(C_INCLUDES)

include $(TOPDIR)/port/$(CONFIG_PORT)/envir.mak

