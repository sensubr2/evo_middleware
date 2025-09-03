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
# $brcm_Workfile: hdi4_rules.inc $
# $brcm_Revision: NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/2 $
# $brcm_Date: 1/12/12 8:13p $
#
# Module Description:
#	Generic rules for building HDI4 source
#
# Revision History:
#
# $brcm_Log: /HDI/Hdi_4/board/common/build/hdi4_rules.inc $
# 
# NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/2   1/12/12 8:13p sureshkn
# CSP447275: Taking in new changes related to HDI.
# 
# NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:44p sureshkn
# CSP447275: Port Nexus based HDI4 for 7358
# 
# NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/1   6/16/10 12:16p cnovak
# CSP321837: Move env target from makefile to here.
# 
# cnovak_NDS_HDI4_M3/6   6/24/09 5:49p cnovak
# CSP238964: Move HDI object modules from the Nexus tree to the HDI board
# directory.
# 
# cnovak_NDS_HDI4_M3/5   6/16/09 6:15p cnovak
# CSP237124: Remove qccore faked library. No longer required.
# 
# cnovak_NDS_HDI4_M3/4   4/29/09 10:30a cnovak
# CSP226246: Copy reset.o to reset_ram.o to match NDS TestTool.
# 
# cnovak_NDS_HDI4_M3/3   4/28/09 10:30a cnovak
# CSP226608: reset.o must be deleted from the archive so it can be linked
# separately.
# 
# cnovak_NDS_HDI4_M3/2   4/27/09 5:54p cnovak
# CSP174702: Remove redundant -f from RM command.
# 
# cnovak_NDS_HDI4_M3/1   9/19/08 5:28p cnovak
# CSP174702: New build rules
# 
############################################################################


#
# Rules for building HDI source
#
$(HDI4_OBJ_DIR)/HDI/%.o: %.c
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR)/HDI >& /dev/null
	@echo "[Compile... $(notdir $<) (hdi)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

$(HDI4_OBJ_DIR)/HDI/%.o: %.cpp
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR)/HDI >& /dev/null
	@echo "[Compile... $(notdir $<) (hdi)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) -c $< -o $@

$(HDI4_OBJ_DIR)/HDI/%.o: %.s
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR)/HDI >& /dev/null
	@echo "[Assemble... $(notdir $<) (hdi)]"
	$(Q_)$(CC) $(CDEP_FLAG) $(CFLAGS) $(HDI_CFLAGS) $(HDI_AFLAGS) -c $< -o $@

#
# Rule for building our libraries. 
#
$(HDI4_LIBRARY): $(HDI_OBJECTS) $(MAKEFILE)
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR) >& /dev/null
	@echo "[Archive... $(notdir $@)]"
	-$(Q_)$(RM) $@
	-$(Q_)$(AR) rcs $@ $^
	-$(Q_)$(AR) d $@ reset.o

$(NEXUS_LIBRARY): $(NEXUS_STATIC_LIB) $(MAKEFILE)
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR) >& /dev/null
	@echo "[Copy... $(notdir $<) (hdi)]"
	-$(Q_)$(CP) $< $@

$(MAGNUM_LIBRARY): $(MAGNUM_LIB) $(MAKEFILE)
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR) >& /dev/null
	@echo "[Copy... $(notdir $<) (hdi)]"
	-$(Q_)$(CP) $< $@

$(CORE_FAKED_LIBRARY): $(CORE_FAKED_OBJECTS) $(MAKEFILE)
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR) >& /dev/null
	@echo "[Archive... $(notdir $@)]"
	-$(Q_)$(RM) $@
	-$(Q_)$(AR) rcs $@ $^

$(HDI4_DRIVERS): $(NEXUS_OBJECTS) $(MAGNUM_OBJECTS) $(MAGNUM_PRECOMPILED_OBJECTS) $(HDI_OBJECTS) $(MAKEFILE)
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR) >& /dev/null
	@echo "[Archive... $(notdir $@)]"
	-$(Q_)$(RM) $@
	-$(Q_)$(AR) rcs $@ $^
	-$(Q_)$(AR) d $@ reset.o

$(RESET_OBJECT): $(HDI4_OBJ_DIR)/HDI/reset.o $(MAKEFILE)
	-$(Q_)$(MKDIR) $(HDI4_OBJ_DIR) >& /dev/null
	@echo "[Copy... $(notdir $<) (hdi)]"
	-$(Q_)$(CP) $< $@
	-$(Q_)$(CP) $@ $(dir $@)reset_ram.o


#
# Allows us to dump a bunch of env values for debugging
#
env:
	@echo "HDI4_BOARD="$(HDI4_BOARD)
	@echo "BOARD_PATH="$(BOARD_PATH)
	@echo "NEXUS_TOP="$(NEXUS_TOP)
	@echo "BCHP_CHIP="$(BCHP_CHIP)
	@echo "BCHP_VER="$(BCHP_VER)
	@echo "PLATFORM="$(PLATFORM)
	@echo "OS="$(OS)
	@echo
	@echo "HDI_DEFINES="$(HDI_DEFINES)
	@echo
	@echo "HDI_CFLAGS="$(HDI_CFLAGS)
	@echo
	@echo "HDI_SOURCE_DIRS="$(HDI_SOURCE_DIRS)
	@echo
	@echo "HDI_OBJECTS="$(HDI_OBJECTS)
	@echo
	@echo "HDI_INCLUDES="$(HDI_INCLUDES)
	@echo
	@echo "UCOS_INCLUDES="$(UCOS_INCLUDES)
	@echo "NEXUS_CFLAGS="$(NEXUS_CFLAGS)
	@echo "CFLAGS="$(CFLAGS)

