#*  Jungo Confidential, Copyright (c) 2008 Jungo Ltd.  http://www.jungo.com *
NDS_ROOT=/cygdrive/k/Sde5.03
TOOL_CHAIN_ROOT=$(NDS_ROOT)/bin
CFG_ROOT=$(NDS_ROOT)/stdcfg

#C_INCLUDES += -I$(NDS_ROOT)/include -I$(NDS_CORE_4_2)\inc \
#	      -I$(NDS_HDI_4_2)\inc -I$(NDS_CORE_4_2)\src\core_code\inc \
#	      -I$(NDS_CORE_4_2)\src\core_code\usb -I$(NDS_XTVPVR_4_2)\inc \
 #             -I$(TOPDIR)\vendor\nds\include -I$(NDS_CORE_4_2)\src\core_code

C_INCLUDES += -I$(TOPDIR)/../../$(LIBRARIES_SRCDIR_core_4_0)/treck/code \
     		  -I$(TOPDIR)/../../$(LIBRARIES_INCDIR_api_4_0) \
		      -I$(TOPDIR)/../../$(LIBRARIES_INCDIR_hdi_4_0)	\
		      -I$(TOPDIR)/../../$(LIBRARIES_INCDIR_core_4_0) \
              -I$(TOPDIR)/../../Kernel2/Inc  \
#	    	  -I$(TOPDIR)/port/nds/include \              


#C_FLAGS += -c2 -wn -cpp -warn-unused -fdisable-text -falign1 -D__wtypes_h__ \
#	   -DTRECK_USED -DHUV01MS

C_FLAGS +=  -DTRECK_USED

CC = $(TOOL_CHAIN_ROOT)/sde-gcc
LD = $(TOOL_CHAIN_ROOT)/sde-ld
AR = $(TOOL_CHAIN_ROOT)/sde-gcc

