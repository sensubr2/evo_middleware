#*  Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com *
NDS_ROOT=/cygdrive/c/nds/tools/DCU_5517/current
NDS_CORE=W:\components\core
NDS_CORE_4_2=$(NDS_CORE)\core_4_2
NDS_HDI_4_2=$(NDS_CORE)\hdi_4_2
NDS_XTVPVR_4_2=$(NDS_CORE)\xtvpvr_4_2
TOOL_CHAIN_ROOT=$(NDS_ROOT)/bin
CFG_ROOT=$(NDS_ROOT)/stdcfg
LIB_EXTERNAL=port/nds/xosglue_dbox_debug.lib

C_INCLUDES += -I$(NDS_ROOT)/include -I$(NDS_CORE_4_2)\inc \
	      -I$(NDS_HDI_4_2)\inc -I$(NDS_CORE_4_2)\src\core_code\inc \
	      -I$(NDS_CORE_4_2)\src\core_code\usb -I$(NDS_XTVPVR_4_2)\inc \
              -I$(TOPDIR)\vendor\nds\include -I$(NDS_CORE_4_2)\src\core_code \
	      -I$(NDS_CORE)\kernel3\inc

C_FLAGS += -c2 -wn -cpp -warn-unused -fdisable-text -falign1 -D__wtypes_h__ \
	   -DTRECK_USED -DPHV03MS

CC = $(TOOL_CHAIN_ROOT)/st20cc
LD = $(TOOL_CHAIN_ROOT)/st20libr
AR = $(TOOL_CHAIN_ROOT)/st20libr

