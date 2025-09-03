#############################################################################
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
# $brcm_Workfile: hdi4_drivers.inc $
# $brcm_Revision: sureshkn_97358_NDS_HDI4_M3.1/4 $
# $brcm_Date: 3/8/12 8:12p $
#
# Module Description:
#
# Revision History:
#
# $brcm_Log: /HDI/Hdi_4/board/97358/build/hdi4_drivers.inc $
# 
# sureshkn_97358_NDS_HDI4_M3.1/4   3/8/12 8:12p sureshkn
# CSP494266: Include paths for NSK2 compilation.
# 
# sureshkn_97358_NDS_HDI4_M3.1/3   1/12/12 8:13p sureshkn
# CSP494266: Add support for NSK-2 in HDI for BCM7301
# 
# 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/8/11 11:19p ksk
# CSP454145: Adding enet.inc
# 
# sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:10p sureshkn
# CSP447275: Port Nexus based HDI4 for 7358
# 
# NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/3   6/16/10 4:46p cnovak
# CSP198038: Convert STACK_START_ADDRESS into compiler/assembler defines.
# 
# NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/2   6/16/10 12:16p cnovak
# CSP321837: Add HDI4_HAS_ define automatically based on installed
# components.
# 
# NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/1   6/3/10 6:14p cnovak
# CSP321825: Disable trigraph warnings.
# 
# NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   5/4/10 8:07p ksk
# CSP313319: Update build flags so DVBCI_SUPPORT flag will control DVBCI
# modules.
# 
# cnovak_NDS_HDI4_M3/9   6/24/09 5:48p cnovak
# CSP238964: Move HDI object modules from the Nexus tree to the HDI board
# directory.
# 
# cnovak_NDS_HDI4_M3/8   6/16/09 6:15p cnovak
# CSP237124: Remove qccore faked library. No longer required.
# 
# cnovak_NDS_HDI4_M3/7   4/29/09 10:34a cnovak
# CSP226246: Text start address now defined in hdi4_config.inc. Change
# ROM_TEXT_ADRS to TEXT_START_ADDRESS.
# 
# cnovak_NDS_HDI4_M3/6   4/28/09 6:16p cnovak
# CSP226246: Change ROM_TEXT_ADRS to 0x80010000
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/2   2/20/09 8:12a agadre
# CSP180387: Update build flags so a single ICAM_SUPPORT flag will
# control CA modules.
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/1   11/12/08 2:30p agadre
# CSP180387: Add CA driver module
# 
# cnovak_NDS_HDI4_M3/2   9/23/08 11:59a cnovak
# CSP174702: Still playing with the build rules.
# 
# cnovak_NDS_HDI4_M3/1   9/19/08 3:17p cnovak
# CSP174702:
# 
# cnovak_NDS_HDI4_M3/1   9/19/08 1:14p cnovak
# CSP174702:
# 
#############################################################################

#
# This file defines the HDI library includes and source
#

#
# Legacy support for our name change from HDI_ROOT to HDI4_TOP
#
HDI_ROOT := $(HDI4_TOP)


#############################################################################
# Handle HDI modules
##########################

# The HDI drivers
HDI_COMPONENTS =
HDI_COMPONENTS += audio
HDI_COMPONENTS += base
#HDI_COMPONENTS += bn
HDI_COMPONENTS += board
ifeq ($(ICAM_SUPPORT),y)
HDI_COMPONENTS += ca
endif
ifeq ($(DVBCI_SUPPORT),y)
HDI_COMPONENTS += ci
endif
ifeq ($(NSK2_SUPPORT),y)
HDI_COMPONENTS += nsk2
endif
HDI_COMPONENTS += demux
HDI_COMPONENTS += enet
HDI_COMPONENTS += flash
HDI_COMPONENTS += frontend
#HDI_COMPONENTS += modem
HDI_COMPONENTS += nvram
HDI_COMPONENTS += osd
HDI_COMPONENTS += rs232
HDI_COMPONENTS += sectn
HDI_COMPONENTS += still
HDI_COMPONENTS += stubs
HDI_COMPONENTS += usb
HDI_COMPONENTS += usrio
#HDI_COMPONENTS += vcr
HDI_COMPONENTS += video


ifneq ($(HDI_COMPONENTS),)
include $(foreach hdi_comp,$(HDI_COMPONENTS),$(HDI4_TOP)/$(hdi_comp)/$(hdi_comp).inc)
endif

# Objects are separated by module name.  Combine into a single variable.
HDI_INCLUDES := $(foreach module, $(HDI_MODULES), $($(module)_INCLUDES))
HDI_SOURCES := $(foreach module, $(HDI_MODULES), $($(module)_SOURCES))
HDI_DEFINES := $(foreach module, $(HDI_MODULES), $($(module)_DEFINES))

#
# Create a list of HDI4_HAS_<component> defines based on the installed components. 
#
HDI_DEFINES += $(sort $(foreach hdi_comp,$(HDI_MODULES),HDI4_HAS_$(hdi_comp)))

#
# Build a list of modules for our own "minicore"
#
include $(HDI4_TOP)/core_faked/core_faked.inc
CORE_FAKED_OBJECTS = $(sort $(patsubst %, $(HDI4_OBJ_DIR)/HDI/%.o, $(notdir $(basename $(CORE_FAKED_SOURCES)))))

#
# For now, Nexus is handling HDI4_INCLUDES and UCOS_INCLUDES. We need to add
# the path for the XTV headers
#
HDI_INCLUDES += $(XTV_INCLUDES)

#
# This version of the compiler generated trigraph warnings for trigraphs (i.e. "??")
# in comments. Turn the warnings off. 
#
NEXUS_CFLAGS += -Wno-trigraphs

# Include Nexus_base.h
NEXUS_CFLAGS += -I$(NEXUS_TOP)/base/include -I$(NEXUS_TOP)/base/include/ucos

#
# Put our objects along with the rest of them in the Nexus tree
#
HDI_OBJECTS += $(sort $(patsubst %, $(HDI4_OBJ_DIR)/HDI/%.o, $(notdir $(basename $(HDI_SOURCES)))))

HDI_CFLAGS += $(sort $(addprefix -I,$(HDI_INCLUDES)))
HDI_CFLAGS += $(sort $(addprefix -D,$(HDI_DEFINES)))
ifndef STACK_START_ADDRESS
$(error You must set STACK_START_ADDRESS)
endif 
HDI_CFLAGS += -DSTACK_START_ADDRESS=$(STACK_START_ADDRESS)

HDI_AFLAGS += -D_ASMLANGUAGE -x assembler-with-cpp -DMIPS_SDE 
# The code that uses these flags needs to be cleaned up and removed
HDI_AFLAGS += -DTEXT_START_ADDRESS=$(TEXT_START_ADDRESS)
HDI_AFLAGS += -DSTACK_START_ADDRESS=$(STACK_START_ADDRESS)

HDI_SOURCE_DIRS += $(sort $(patsubst %, %, $(dir $(HDI_SOURCES))))
HDI_SOURCE_DIRS += $(sort $(patsubst %, %, $(dir $(CORE_FAKED_SOURCES))))

#
# Add the Include paths incase NSK2 is defined.
#
ifeq ($(NSK2_SUPPORT),y)
$(NEXUS_CFLAGS) +=NSK2_SUPPORT=y NSK2_ECM_SUPPORT=y NSK2_EMM_SUPPORT=y NSK2_SMARTCARD_SUPPORT=y
HDI_CFLAGS += -MMD -I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/include \
		-I$(NEXUS_TOP)/extensions/nsk2/nsk2hdi/$(BCHP_CHIP)/include  \
		-I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/smartcard_ext/include  \
		-I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/ecm_ext/include  \
		-I$(NEXUS_TOP)/extensions/nsk2/nsk2hdx/$(BCHP_CHIP)/emm_ext/include
endif

