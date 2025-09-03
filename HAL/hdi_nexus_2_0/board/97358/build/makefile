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
# $brcm_Revision: sureshkn_97358_NDS_HDI4_M3.1/1 $
# $brcm_Date: 8/16/11 7:10p $
#
# Module Description:
#
# Revision History:
#
# $brcm_Log: /HDI/Hdi_4/board/97358/build/makefile $
# 
# sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:10p sureshkn
# CSP447275: Port Nexus based HDI4 for 7358
# 
# NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/1   6/16/10 12:14p cnovak
# CSP321837: Move the env target to hdi4_rules.inc
# 
# cnovak_NDS_HDI4_M3/13   6/24/09 5:50p cnovak
# CSP238964: More changes to support OEM board directories.
# 
# cnovak_NDS_HDI4_M3/12   6/16/09 6:16p cnovak
# CSP237124: Remove qccore faked library. No longer required.
# 
# cnovak_NDS_HDI4_M3/11   4/29/09 10:31a cnovak
# CSP226246: Rename brcm_drivers to libmaindrv to match NDS TestTool.
# 
# cnovak_NDS_HDI4_M3/10   11/19/08 2:42p cnovak
# CSP174702: Back out changes for NEXUS_TOP
# 
# cnovak_NDS_HDI4_M3/9   11/19/08 1:25p cnovak
# CSP174702: Assume NEXUS_TOP if not set.
# 
# cnovak_NDS_HDI4_M3/8   11/17/08 5:58p cnovak
# CSP174702: Use HDI4_BOARD where appropriate.
# 
# cnovak_NDS_HDI4_M3/6   11/17/08 5:32p cnovak
# CSP174702: Use HDI4_BOARD for HDI output directory.
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/1   11/12/08 2:31p agadre
# CSP180387: Use full path names for the .inc files.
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

#
# Need to know where the top of our HDI4 tree is. 
#
ifndef HDI4_TOP
$(error HDI4_TOP not defined. HDI4_TOP is the root directory of the HDI tree)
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

#
# Define the default target before anyone else can. Build everything
#
all: hdi magnum nexus core_faked rst drivers 


#
# Set build variables that we know about. This may need to be replaced with
# actual environment variables, but for now it works
#
include  ./hdi4_config.inc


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
include  ./hdi4_drivers.inc


#
# Define where we want the output to live. This macro comes after hdi4_drivers because
# we need a definition for BOARD_PATH - it may not be within the driver tree
#
ifndef BOARD_PATH
$(error BOARD_PATH not defined. hdi4_drivers probably not included yet)
endif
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
MAKEFILE             := makefile hdi4_drivers.inc $(HDI4_TOP)/board/common/build/hdi4_rules.inc


#
# This is the minimum needed to compile and link with Nexus
#
CFLAGS += $(NEXUS_CFLAGS)
CFLAGS += $(addprefix -I,$(NEXUS_APP_INCLUDE_PATHS))
CFLAGS += $(addprefix -D,$(NEXUS_APP_DEFINES))

#
# Define our targets
#
nexus: $(NEXUS_LIBRARY)

magnum: $(MAGNUM_LIBRARY)

drivers: $(HDI4_DRIVERS) rst

hdi: $(HDI4_LIBRARY) rst

rst: $(RESET_OBJECT)

core_faked: $(CORE_FAKED_LIBRARY)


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
clean: nexus_clean cleanhdi

#
# Setup the vpath so we can find all the source
#
vpath %.c   $(HDI_SOURCE_DIRS)
vpath %.cpp $(HDI_SOURCE_DIRS)
vpath %.s   $(HDI_SOURCE_DIRS)


#
# Include the standard rules. This should allow applications to build 
# the drivers without replicating too much
#
include  $(HDI4_TOP)/board/common/build/hdi4_rules.inc







