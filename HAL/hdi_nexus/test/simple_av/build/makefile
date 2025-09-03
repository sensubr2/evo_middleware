############################################################################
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
# $brcm_Workfile: makefile $
# $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/2 $
# $brcm_Date: 9/26/11 11:55a $
#
# Module Description:
#
# Revision History:
#
# $brcm_Log: /HDI/Hdi_4/test/simple_av/build/makefile $
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/2   9/26/11 11:55a sureshkn
# CSP447275: Set the SDE library path correctly.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:43p sureshkn
# CSP447275: Port Nexus based HDI4 for 7358
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/1   6/16/10 12:20p cnovak
# CSP321837: Remove env target.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/19   7/16/09 3:06p agadre
# CSP243683: Add svptest/nskldi.c compilation back to the build. It was
# incorrectly removed.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/18   7/1/09 12:51p agadre
# CSP239740: nskldi.c has moved from the svptest dircetory to the
# Hdi_4\ca directory.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/12   6/24/09 6:28p cnovak
# CSP238964: Support multiple platform builds, including OEM.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/11   6/17/09 2:23p cnovak
# CSP237124: Remove references to qccore faked.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/10   5/29/09 4:33p cnovak
# CSP233214: Move NDS kernel from driver tree to test directory.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/14   5/8/09 9:19a agadre
# CSP228725: Use the driver task manager to figure out what priority we
# should use.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/8   4/29/09 10:35a cnovak
# CSP226246: Change brcm_drivers to libmaindrv. Text start address now
# comes from hdi4_config.inc.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/12   4/10/09 4:04p agadre
# CSP208604: Fix build system so that either DO_SVPTEST or DO_ICAMTEST
# can be turned on to do the ICAM & SVP tests respectively.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/11   4/10/09 2:19p agadre
# CSP208604: Set default simple_av compile to turn off ICAM & SVP tests.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/10   4/10/09 10:07a agadre
# CSP208604: Add SVP flag and build depndencies.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/9   3/4/09 9:43a agadre
# CSP180387: Fix ndsca.o dependency.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/8   3/4/09 8:06a agadre
# CSP180387: Add but disable SVP building.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/7   2/20/09 8:19a agadre
# CSP208604: Update dependencies for the SVP Harmonizer build.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/5   1/29/09 10:46a cnovak
# CSP202415: Tweak makefile to build non-CA enabled simple_av
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/5   1/9/09 12:39p agadre
# CSP202415: Updated to use the NDS pre-compiled kernel.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/4   1/8/09 8:08a agadre
# CSP202415: Update simpel_av makefile to build with NEXUS.
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/3   12/10/08 2:29p cnovak
# CSP174702: Replace PLATFORM with HDI4_BOARD
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/2   11/12/08 2:38p agadre
# CSP180387: Update makefile to build CA
# 
# 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/M3_NDS_HDI4/1   10/24/08 2:38p agadre
# CSP175308: simple_av makefile
# 
# cnovak_NDS_HDI4_M3/5   9/23/08 12:04p cnovak
# CSP174702: Still tweaking on build rules.
# 
# cnovak_NDS_HDI4_M3/4   9/19/08 3:16p cnovak
# CSP174702: Checkpoint
# 
# cnovak_NDS_HDI4_M3/3   9/19/08 1:06p cnovak
# CSP174702: Rewrite makefile. First draft.
# 
############################################################################

# Put our build config variables at the top

APPNAME   = simple_av

# Build with CA Tests 
DO_ICAMTEST    ?= n
# Build the ICAM test library from source
BUILD_ICAMTESTLIB ?= n

# Build with SVP test 
DO_SVPTEST   ?= n
# Build the SVP  library from source
BUILD_SVPTESTLIB ?= n

# Use the NDS verifier
VERIFIER  ?= n
 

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
# Define the default target before anyone else can. Build everything
#
all : drivers icamtestlib  svptestlib core_faked $(APPNAME)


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


# Set up local test app
APPDIR		=	$(HDI4_TOP)/test/simple_av
APPOBJDIR	=	$(APPDIR)/$(OS).$(ARCH).$(NEXUS_OBJ_DIR_SUFFIX).$(HDI4_BOARD)

TESTOBJS  	= 	$(APPOBJDIR)/simple_av.o 
TESTOBJS 	+= 	$(APPOBJDIR)/osd.o


ICAMTESTLIB = $(APPOBJDIR)/icamtestlib.a
SVPTESTLIB  = $(APPOBJDIR)/svptestlib.a


ifeq ($(DO_ICAMTEST), y)
BUILD_ICAMTESTLIB := y
CFLAGS += -DUCOS -DCATEST -DICAM_SCR3_TEST 
else
ifneq ($(DO_SVPTEST), y)
# Only add ndsca if we have are not doing SVP test but have
# turned on ICAM support.
ifeq ($(ICAM_SUPPORT), y)
TESTOBJS += $(APPOBJDIR)/ndsca.o
endif
endif
endif

ifeq ($(DO_SVPTEST), y)
BUILD_SVPTESTLIB := y
BUILD_ICAMTESTLIB := y
CFLAGS += -DDO_SVPTEST -DUCOS -DCATEST -DICAM_SCR3_TEST 
endif

ifeq ($(BUILD_ICAMTESTLIB), y)

ifneq ($(VERIFIER), y)
ICAMOBJS  += $(APPOBJDIR)/icamstub.o
endif

ICAMOBJS  += \
	$(APPOBJDIR)/cadata.o \
	$(APPOBJDIR)/arg.o \
	$(APPOBJDIR)/cwencryp.o \
	$(APPOBJDIR)/catest_scr3.o \
	$(APPOBJDIR)/catest3.o \
	$(APPOBJDIR)/catest2.o \
	$(APPOBJDIR)/catest1.o \
	$(APPOBJDIR)/bicm_cli_util.o \
	$(APPOBJDIR)/camain.o \
	$(APPOBJDIR)/icam_porting.o

CFLAGS   += -I../icamtest


vpath %.c 	$(APPDIR)/icamtest

endif

ifeq ($(BUILD_SVPTESTLIB), y)
SVPOBJS 	+= \
	$(APPOBJDIR)/ucos_os.o \
	$(APPOBJDIR)/DFG_debugTask.o \
	$(APPOBJDIR)/IRDcomGlue.o \
	$(APPOBJDIR)/XDFG_Debug.o \
	$(APPOBJDIR)/XOBJECT_basic.o \
	$(APPOBJDIR)/XOBJECT_structs.o \
	$(APPOBJDIR)/XRPC_modules_main.o \
	$(APPOBJDIR)/XRPC.o \
	$(APPOBJDIR)/XRPC_server_reset.o \
	$(APPOBJDIR)/XRPC_server_cahdiver.o \
	$(APPOBJDIR)/XRPC_server_harm_tests.o \
	$(APPOBJDIR)/XRPC_server_nskhal.o \
	$(APPOBJDIR)/XRPC_server_nskldi.o \
	$(APPOBJDIR)/XRPC_server_qc_tests.o \
	$(APPOBJDIR)/XRPC_server_svpldi.o \
	$(APPOBJDIR)/XCom.o \
    $(APPOBJDIR)/XComSend.o \
	$(APPOBJDIR)/XComRcv.o \
	$(APPOBJDIR)/XRemoteMsg.o \
	$(APPOBJDIR)/svp_reset.o \
	$(APPOBJDIR)/harm_tests.o \
	$(APPOBJDIR)/QC_Tests.o \
	$(APPOBJDIR)/svp_porting.o \
	$(APPOBJDIR)/bsvp_hdi_util.o \
	$(APPOBJDIR)/bsvp_hdi_io.o \
	$(APPOBJDIR)/nskldi.o



CFLAGS += -DBHSM_AEGIS_SUPPORT -DBICM_ICAM2 -DBHSM_DEBUG_FEATURE=1
CFLAGS += -DBSP_SVP -DBSP_GVP -DBSP_NDS -D__LINUX__ -DSOCKET_GLUE_SERVER -D__ghs 
CFLAGS += -D__LittleEndian -DXRPC_MODULES_SERVER -DBSP_DEBUG_NSK_FLAGS
CFLAGS += -DBSP_RPC -DQC_svpldi -DQC_reset -DQC_qc_tests -DQC_nskldi -DQC_nskhal
CFLAGS += -DQC_harm_tests -DQC_cahdiver


CFLAGS   += -I../svptest/os
CFLAGS   += -I../svptest/server
CFLAGS   += -I../svptest/xremotemsg
CFLAGS   += -I../svptest/misc

vpath %.c 	$(APPDIR)/svptest
vpath %.c 	$(APPDIR)/svptest/os
vpath %.c 	$(APPDIR)/svptest/server
vpath %.c 	$(APPDIR)/svptest/xremotemsg
vpath %.c 	$(APPDIR)/svptest/misc

endif


ifeq ($(VERIFIER), y)
CFLAGS += -DINC_VERIFIER
VERLIB = ../j3_harmonizer_ucos_256_LE.a
else
VERLIB = 
endif

APP_LIBS += $(HDI4_DRIVERS) $(KERNEL) $(CORE_FAKED_LIBRARY)

ifeq ($(DO_ICAMTEST), y)
APP_LIBS += $(ICAMTESTLIB)
endif 

ifeq ($(DO_SVPTEST), y)
APP_LIBS += $(SVPTESTLIB)
APP_LIBS += $(ICAMTESTLIB)
endif

ifeq ($(VERIFIER), y)
APP_LIBS += $(VERLIB)
endif 

CFLAGS   += -I..
CFLAGS   += -I$(APPDIR)/../inc

LIBPATH = $(PATH)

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
# This is the pre-built NDS kernel
#
NDS_KERNEL 	= $(HDI4_TOP)/test/kernel2/kernel2.a
#
# This is the Broadcom compiled kernel
#
BRCM_KERNEL = $(HDI4_TOP)/../kernel2/obj.97325.core.el/kernel2.a

KERNEL    	=  $(NDS_KERNEL)

# Reset object
RESET_OBJECT         := $(HDI4_OBJ_DIR)/reset.o


#
# This is the minimum needed to compile and link with Nexus
#
CFLAGS += $(NEXUS_CFLAGS)
CFLAGS += $(addprefix -I,$(NEXUS_APP_INCLUDE_PATHS))
CFLAGS += $(addprefix -D,$(NEXUS_APP_DEFINES))

#
# Define our targets
#

icamtestlib: $(APPOBJDIR)/icamtestlib.a

$(APPOBJDIR)/icamtestlib.a: $(ICAMOBJS) makefile
ifeq ($(BUILD_ICAMTESTLIB), y)
	# Build the icam test library
	@echo [Create... $(notdir $@)]
	@ [ -d $(APPOBJDIR) ] || mkdir $(APPOBJDIR)
	@$(RM) -f $@
	@$(LIBAR) $@ $(ICAMOBJS)
else 
	@echo [Copy... $(notdir $@)]
	@ [ -d $(APPOBJDIR) ] || mkdir $(APPOBJDIR)
	@$(CP) -f ../icamtest/icamtestlib.a $@
	@chmod +w $@
endif


svptestlib: $(APPOBJDIR)/svptestlib.a

$(APPOBJDIR)/svptestlib.a: $(SVPOBJS) makefile
ifeq ($(BUILD_SVPTESTLIB), y)
	# Build the svp test library
	@echo [Create... $(notdir $@)]
	@ [ -d $(APPOBJDIR) ] || mkdir $(APPOBJDIR)
	@$(RM) -f $@
	@$(LIBAR) $@ $(SVPOBJS)
else 
	@echo [Copy... $(notdir $@)]
	@ [ -d $(APPOBJDIR) ] || mkdir $(APPOBJDIR)
	@$(CP) -f ../svptest/svptestlib.a $@
	@chmod +w $@
endif



$(APPNAME): $(MAKEFILE) drivers $(APPOBJDIR)/$(APPNAME).elf
	@$(CP) $(APPOBJDIR)/$(APPNAME).elf $(APPOBJDIR)/$(APPNAME)_syms.elf
	@$(STRIP) $(APPOBJDIR)/$(APPNAME).elf 
	@gzip -f $(APPOBJDIR)/$(APPNAME).elf 

$(APPOBJDIR)/$(APPNAME).elf: $(RESETOBJ) $(TESTOBJS)
	@echo [Link... $(notdir $@)]
	$(Q_)$(LD) $(LFLAGS) -Map $(APPOBJDIR)/$(APPNAME).map \
		$(RESET_OBJECT) $(TESTOBJS) $(STUBOBJS) \
		-L$(LIBRARY_PATH)/el/mips32/sof \
		--start-group $(APP_LIBS) -lc -le --end-group \
		-o $(APPOBJDIR)/$(APPNAME).elf


nexus: $(NEXUS_LIBRARY)

magnum: $(MAGNUM_LIBRARY)

drivers: $(HDI4_DRIVERS) rst

hdi: $(HDI4_LIBRARY) rst

rst: $(RESET_OBJECT)

core_faked: $(CORE_FAKED_LIBRARY)


# Clean simple_av
cleansav:
	-$(Q_)$(RM) -rf $(APPOBJDIR)/*

#
# Clean just the HDI drivers
#
cleanhdi:
	-$(Q_)$(RM) -rf *.d
	-$(Q_)$(RM) -rf $(NEXUS_OBJ_DIR)/HDI/*  # */ 
	-$(Q_)$(RM) -rf $(HDI4_OBJ_DIR)/*  # */

#
# Clean just Magnum
#
cleanmagnum:
	-$(Q_)$(RM) -rf $(NEXUS_OBJ_DIR)/MAGNUM/*  # */

#
# Clean Nexus+Magnum
#
cleannexus: nexus_clean

#
# Clean Nexus/Magnum and HDI
#
clean: nexus_clean cleanhdi cleansav

icamclean:
	$(Q_)$(RM) -rf $(ICAMOBJS)

#
# Setup the vpath so we can find all the source
#
vpath %.c   $(HDI_SOURCE_DIRS)
vpath %.cpp $(HDI_SOURCE_DIRS)
vpath %.s   $(HDI_SOURCE_DIRS)
vpath %.c 	$(APPDIR) 

#
# Include the standard rules. This should allow applications to build 
# the drivers without replicating too much
#
include $(HDI4_TOP)/board/common/build/hdi4_rules.inc


$(APPOBJDIR)/%.o: ../%.c
	$(Q_)$(MKDIR) $(APPOBJDIR) >& /dev/null
	@echo "[Compile... $(notdir $<) (test)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@


$(APPOBJDIR)/%.o: ../icamtest/%.c
	$(Q_)$(MKDIR) $(APPOBJDIR) >& /dev/null
	@echo "[Compile... $(notdir $<) (test)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

$(APPOBJDIR)/%.o: ../svptest/os/%.c
	$(Q_)$(MKDIR) $(APPOBJDIR) >& /dev/null
	@echo "[Compile... $(notdir $<) (test)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

$(APPOBJDIR)/%.o: ../svptest/server/%.c
	$(Q_)$(MKDIR) $(APPOBJDIR) >& /dev/null
	@echo "[Compile... $(notdir $<) (test)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

$(APPOBJDIR)/%.o: ../svptest/xremotemsg/%.c
	$(Q_)$(MKDIR) $(APPOBJDIR) >& /dev/null
	@echo "[Compile... $(notdir $<) (test)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

$(APPOBJDIR)/%.o: ../svptest/misc/%.c
	$(Q_)$(MKDIR) $(APPOBJDIR) >& /dev/null
	@echo "[Compile... $(notdir $<) (test)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

