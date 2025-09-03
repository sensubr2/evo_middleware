############################################################
#     (c)2003-2008 Broadcom Corporation
#  
#  This program is the proprietary software of Broadcom Corporation and/or its licensors,
#  and may only be used, duplicated, modified or distributed pursuant to the terms and
#  conditions of a separate, written license agreement executed between you and Broadcom
#  (an "Authorized License").  Except as set forth in an Authorized License, Broadcom grants
#  no license (express or implied), right to use, or waiver of any kind with respect to the
#  Software, and Broadcom expressly reserves all rights in and to the Software and all
#  intellectual property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU
#  HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY
#  NOTIFY BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.  
#   
#  Except as expressly set forth in the Authorized License,
#   
#  1.     This program, including its structure, sequence and organization, constitutes the valuable trade
#  secrets of Broadcom, and you shall use all reasonable efforts to protect the confidentiality thereof,
#  and to use this information only in connection with your use of Broadcom integrated circuit products.
#   
#  2.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS" 
#  AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR 
#  WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH RESPECT TO 
#  THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND ALL IMPLIED WARRANTIES 
#  OF TITLE, MERCHANTABILITY, NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, 
#  LACK OF VIRUSES, ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION 
#  OR CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF 
#  USE OR PERFORMANCE OF THE SOFTWARE.
#  
#  3.     TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR ITS 
#  LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL, INDIRECT, OR 
#  EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY WAY RELATING TO YOUR 
#  USE OF OR INABILITY TO USE THE SOFTWARE EVEN IF BROADCOM HAS BEEN ADVISED OF 
#  THE POSSIBILITY OF SUCH DAMAGES; OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT 
#  ACTUALLY PAID FOR THE SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE 
#  LIMITATIONS SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF 
#  ANY LIMITED REMEDY.
# 
# $brcm_Workfile: Makefile $
# $brcm_Revision: $
# $brcm_Date: $
#
# Module Description:
#
# Revision History:

# 
############################################################

#
# Find the app to build
#
ifeq ($(FAKE_NSK2_TEST), y)
APPNAME = nsk2fake
endif

ifeq ($(VERIFIER_SUPPORT), y)
APPNAME = nsk2real
endif

ifeq ($(RPC_SUPPORT), y)
APPNAME = nsk2rpc
endif

#
# Define the default target before anyone else can. Build everything
#
all: drivers core_faked $(APPNAME)

#
# Need to know where the top of our HDI4 tree is. 
#
ifndef HDI4_TOP
$(error HDI4_TOP not defined. HDI_TOP is the root directory of the HDI tree)
endif
#
# Need to know where the top of our NEXUS tree is. This is better than using
# assumptions and softlinks
#
ifndef NEXUS_TOP
$(error NEXUS_TOP not defined. NEXUS_TOP is the root directory of the Nexus tree)
endif
#
# NDS owns the HDI4 include files. Moving these out of our HDI4 tree should
# keep people from trying to modify them. 
#
ifndef HDI4_INCLUDES
$(error HDI4_INCLUDES not defined.  HDI4_INCLUDES is the root directory of the HDI4 header files)
endif
#
# uCOS and HDI4 are bound together. Need to know where the uCOS tree is
#
ifndef UCOS_INCLUDES
$(error UCOS_INCLUDES not defined. UCOS_INCLUDES is the root directory of the uCOS tree)
endif
#
# HDI4 makes reference to certain XTV include files
#
ifndef XTV_INCLUDES
$(error XTV_INCLUDES not defined.  XTV_INCLUDES is the root directory of the XTV header files)
endif

ifneq ($(findstring $(HDI4_BOARD), 97401 97454 97453 97325 97358), )
BOARD_PATH = $(HDI4_TOP)/board
else
ifndef HDI4_OEM_TOP
$(warning $(HDI4_BOARD) is not a standard Broadcom board configuration. HDI4_OEM_TOP must be defined)
$(error HDI4_OEM_TOP is the root directory of the OEM specific board configurations)
endif
BOARD_PATH = $(HDI4_OEM_TOP)
endif

#
# Set build variables that we know about. This may need to be replaced with
# actual environment variables, but for now it works
#
include $(BOARD_PATH)/$(HDI4_BOARD)/build/hdi4_config.inc

# Include this to build "applications" using Nexus. For now, our HDI drivers
# are considered an application
include $(NEXUS_TOP)/platforms/$(PLATFORM)/build/platform_app.inc

#
# Include Nexus build last -- This defines nexus_install, nexus_clean, etc.
#
include $(NEXUS_TOP)/build/nexus.inc

#
# Include our rules for building the HDI driver source
#
include $(BOARD_PATH)/$(HDI4_BOARD)/build/hdi4_drivers.inc

#
# Define where the driver libraries lives
#
HDI4_OBJ_DIR := $(BOARD_PATH)/$(HDI4_BOARD)/bin/$(OS).$(ARCH).$(NEXUS_OBJ_DIR_SUFFIX)

#
# Define our names
#
# Sum of all the parts
HDI4_DRIVERS         := $(HDI4_OBJ_DIR)/libmaindrv.a
# Just the HDI4 drivers
HDI4_LIBRARY         := $(HDI4_OBJ_DIR)/libhdi.a
# Nexus + Magnum
NEXUS_LIBRARY        := $(HDI4_OBJ_DIR)/libnexus.a
# Magnum
MAGNUM_LIBRARY       := $(HDI4_OBJ_DIR)/libmagnum.a
# Our CORE stubs used to build HDI test applications
CORE_FAKED_LIBRARY   := $(HDI4_OBJ_DIR)/libcore.a
# The object file that must be linked with first. If we can figure out a
# way around this, things get a bit easer
RESET_OBJECT         := $(HDI4_OBJ_DIR)/reset.o
# List of our local build files. Used for dependancy checking
MAKEFILE             := makefile $(BOARD_PATH)/$(HDI4_BOARD)/build/hdi4_drivers.inc $(HDI4_TOP)/board/common/build/hdi4_rules.inc

#
# This is the pre-built NDS kernel
#
NDS_KERNEL 	= $(HDI4_TOP)/test/kernel2/kernel2.a

KERNEL		= $(NDS_KERNEL)

# Set up local test app
APPDIR		= $(HDI4_TOP)/test/nsk2
APPOBJDIR	= $(APPDIR)/$(OS).$(ARCH).$(NEXUS_OBJ_DIR_SUFFIX).$(HDI4_BOARD)
APP_LIBS 	+= $(HDI4_DRIVERS) $(KERNEL) $(CORE_FAKED_LIBRARY)

ifeq ($(VERIFIER_SUPPORT), y)
APP_LIBS 	+= ../verifier/libharmonizer_nsk2_linux_rel.a
endif

ifeq ($(RPC_SUPPORT), y)
APP_LIBS 	+= ../verifier/libharmonizer_nsk2_linux_rel.a
endif

EXTRA_OBJS := \
		$(APPOBJDIR)/nsk2test.o \
		$(APPOBJDIR)/nsk2_cli_main.o \
		$(APPOBJDIR)/nsk2_cli_util.o \
		$(APPOBJDIR)/nsk2hdi_test_mw.o \
		$(APPOBJDIR)/nsk2hdi_test_func.o \
		$(APPOBJDIR)/nsk2hdi_test_liveplay.o \
		$(APPOBJDIR)/nsk2hdi_test_m2m.o \
		$(APPOBJDIR)/nsk2hdi_test_recpb.o \
		$(APPOBJDIR)/nsk2hdi_test_record.o \
		$(APPOBJDIR)/arg.o \
		$(APPOBJDIR)/catest_ecm.o \
		$(APPOBJDIR)/catest_emm.o \
		$(APPOBJDIR)/catest_scr3.o

# Todo: we could build following files to NSK2HDI and NSK2HDX library 
EXTRA_OBJS += \
#		$(APPOBJDIR)/highhdi121.o \
#		$(APPOBJDIR)/nsk2hdi_usrlib.o \
#		$(APPOBJDIR)/nsk2hdx_usrlib.o \


ifeq ($(FAKE_NSK2_TEST), y)
EXTRA_OBJS += \
		$(APPOBJDIR)/ucos_os.o \
		$(APPOBJDIR)/nsk2hdi.o \
		$(APPOBJDIR)/gskdata_$(BCHP_CHIP).o \
		$(APPOBJDIR)/nskmapi.o \
		$(APPOBJDIR)/nskmdbg.o \
		$(APPOBJDIR)/nskmlock.o \
		$(APPOBJDIR)/m2m_tests_api.o \
		$(APPOBJDIR)/bl_tests_api.o \
		$(APPOBJDIR)/switches.o \
		$(APPOBJDIR)/nskmldi.o 
endif

ifeq ($(RPC_SUPPORT), y)
EXTRA_OBJS += \
		$(APPOBJDIR)/IRDSockGlue.o \
		../verifier/gskdata.o
#		$(APPOBJDIR)/XRemoteMsg.o \
#		$(APPOBJDIR)/XCom.o \
#		$(APPOBJDIR)/XComSend.o \
#		$(APPOBJDIR)/XComRcv.o \
#		$(APPOBJDIR)/cmapi.o \
#		$(APPOBJDIR)/harm_api.o \
#		$(APPOBJDIR)/harm_image_api.o \
#		$(APPOBJDIR)/XRPC_server_bl_tests_api.o \
#		$(APPOBJDIR)/XOBJECT_basic.o  \
#		$(APPOBJDIR)/XOBJECT_structs.o \
#		$(APPOBJDIR)/XRPC.o \
#		$(APPOBJDIR)/XRPC_modules_main.o \
#		$(APPOBJDIR)/XRPC_server_harm_api.o \
#		$(APPOBJDIR)/XRPC_server_harm_image_api.o \
#		$(APPOBJDIR)/XRPC_server_m2m_tests_api.o \
#		$(APPOBJDIR)/XRPC_server_highhdi121.o \
#		$(APPOBJDIR)/XRPC_server_highhdi282.o \
#		$(APPOBJDIR)/icamstub.o 
endif

ifeq ($(FAKE_NSK2_TEST), y)
CFLAGS += -DNSK2_STANDALONE_TEST 
endif

ifeq ($(VERIFIER_SUPPORT), y)
CFLAGS += -DVERIFIER_TEST -DREAL_VERIFIER
endif

ifeq ($(RPC_SUPPORT), y)
CFLAGS += -DNSK2_RPC -DREAL_VERIFIER
endif

CFLAGS += -MMD -I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/include \
	 -I$(NEXUS_TOP)/extensions/nsk2/nsk2hdi/$(BCHP_CHIP)/include  \
	 -I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/smartcard_ext/include  \
	 -I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/ecm_ext/include  \
	 -I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/emm_ext/include  \
	 -I../rpc/xremotemsg/inc -I../rpc/Server/Inc -I../rpc/nsk_cmd \
	 -I../rpc/nsk2_manager/Inc -I../rpc/linux -I../rpc/porting \
	 -I../test -I../userlib \
	 -I$(HDI4_TOP)/test/inc \
	 -I$(HDI4_TOP)/nsk2/userlib \
	 -I../verifier

# By default, have all debug on (except packet content printing)
NDS_RPC_DEBUG_LEVEL?=0

CFLAGS += -DDVD_ADDRESSMODE=32 -DNDS_RPC_DEBUG_LEVEL=$(NDS_RPC_DEBUG_LEVEL) -DXRPC_MODULES_SERVER  -DQC_harm_api -DQC_harm_image_api -DQC_highhdi121 -DQC_highhdi282 -DQC_m2m_tests_api -DQC_bl_tests_api -DSOCKET_GLUE_SERVER

CFLAGS += $(NEXUS_CFLAGS) $(addprefix -I,$(NEXUS_APP_INCLUDE_PATHS)) $(addprefix -D,$(NEXUS_APP_DEFINES)) -I$(NEXUS_TOP)/../BSEAV/lib/netaccel/include 
CFLAGS += $(NEXUS_CFLAGS)
CFLAGS += $(addprefix -I,$(NEXUS_APP_INCLUDE_PATHS))
CFLAGS += $(addprefix -D,$(NEXUS_APP_DEFINES))

# Always build with debug
CFLAGS += -g

#
# This is the minimum needed to compile and link with Nexus
#
$(NEXUS_CFLAGS) +=NSK2_SUPPORT=y NSK2_ECM_SUPPORT=y NSK2_EMM_SUPPORT=y NSK2_SMARTCARD_SUPPORT=y

#
# Setup the vpath so we can find all the source
#
VPATH = ../rpc/xremotemsg/src ../rpc/Server/Src ../rpc/nsk_cmd ../rpc/nsk2_manager/Src ../rpc/ndsposix/ ../rpc/porting ../userlib ../test 

vpath %.cpp $(VPATH)
vpath %.c $(VPATH)
vpath %.c   $(HDI_SOURCE_DIRS)
vpath %.cpp $(HDI_SOURCE_DIRS)
vpath %.s   $(HDI_SOURCE_DIRS)
vpath %.c 	$(APPDIR) 


# Linker flags
#
TEXT_FLAG       = -Ttext $(TEXT_START_ADDRESS)
ENDIAN_FLAG     = -EL

LFLAGS  +=   -g -Map $(TARGET).map   \
	--architecture mips     \
	--stats                 \
	$(ENDIAN_FLAG)          \
	$(TEXT_FLAG)

LIBAR  = $(AR) crs

#
# Clean Nexus/Magnum and HDI
#
clean: nexus_clean cleanhdi cleansav

.PHONY: all drivers clean

# This builds Nexus
drivers: $(HDI4_DRIVERS) rst

core_faked: $(CORE_FAKED_LIBRARY)

rst: $(RESET_OBJECT)

$(APPNAME): $(MAKEFILE) drivers $(APPOBJDIR)/$(APPNAME).elf
	@$(CP) $(APPOBJDIR)/$(APPNAME).elf $(APPOBJDIR)/$(APPNAME)_syms.elf
	@$(STRIP) $(APPOBJDIR)/$(APPNAME).elf 
	@gzip -f $(APPOBJDIR)/$(APPNAME).elf 

$(APPOBJDIR)/$(APPNAME).elf: $(RESETOBJ) $(EXTRA_OBJS)
	@echo [Link... $(notdir $@)]
	$(Q_)$(LD) $(LFLAGS) -Map $(APPOBJDIR)/$(APPNAME).map \
		$(RESET_OBJECT) $(EXTRA_OBJS) $(STUBOBJS) \
		-L$(LIBRARY_PATH)/el/mips32/sof \
		--start-group $(APP_LIBS) -lc -le --end-group \
		-o $(APPOBJDIR)/$(APPNAME).elf

# Implicit rule for building local apps
$(APPOBJDIR)/%.o: %.c
	$(Q_)$(MKDIR) $(APPOBJDIR) >& /dev/null
	@echo "[Compile... $(notdir $<) (test)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

#
# Clean Nexus+Magnum
#
cleannexus: nexus_clean

#
# Clean just the HDI drivers
#
cleanhdi:
	-$(Q_)$(RM) -rf *.d
	-$(Q_)$(RM) -rf $(NEXUS_OBJ_DIR)/HDI/*  # */ 
	-$(Q_)$(RM) -rf $(HDI4_OBJ_DIR)/*  # */

# Clean app
cleansav:
	-$(Q_)$(RM) -rf $(APPOBJDIR)/*

#
# Include the standard rules. This should allow applications to build 
# the drivers without replicating too much
#
include $(HDI4_TOP)/board/common/build/hdi4_rules.inc

install: all

