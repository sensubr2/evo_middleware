############################################################################
#     (c)2003-2009 Broadcom Corporation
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
# $brcm_Workfile: hdi4_config.inc $
# $brcm_Revision: 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5 $
# $brcm_Date: 3/23/12 2:07a $
#
# Module Description:
#   Build configuration 
#
# Revision History:
#
# $brcm_Log: /HDI/Hdi_4/board/97358/build/hdi4_config.inc $
# 
# 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   3/23/12 2:07a ksk
# CSP513984: Mode=Driver. It's correct flag.
# 
# sureshkn_97358_NDS_HDI4_M3.1/7   1/12/12 8:13p sureshkn
# CSP494266: Add support for NSK-2 in HDI for BCM7301
# 
# 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   1/10/12 3:05p ksk
# CSP480749: Move BCHP_VER to A1
# 
# 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   11/1/11 2:40p ksk
# CSP469275: Turn off modules that are not required in HDI driver.
# 
# 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/30/11 12:07a ksk
# CSP460584: Enable DVBCI
# 
# sureshkn_97358_NDS_HDI4_M3.1/3   9/26/11 11:55a sureshkn
# CSP447275: Disable AAC support.
# 
# sureshkn_97358_NDS_HDI4_M3.1/2   8/19/11 7:19p sureshkn
# CSP447275: Port Nexus based HDI4 for 7358
# 
# sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:10p sureshkn
# CSP447275: Port Nexus based HDI4 for 7358
# 
# NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/cnovak_NDS_HDI4_M3.1/1   6/16/10 4:45p cnovak
# CSP198038: Create STACK_START_ADDRESS, used to define the top of the
# stack and the start of the driver memory.
# 
# NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   5/4/10 8:07p ksk
# CSP313319: ADD DVBCI_SUPPORT, default set to "n" in M3.1
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/13   8/31/09 9:05a agadre
# CSP250816: Add the NEXUS_USE_MSGLIB and default to 'n'.
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/12   7/16/09 2:47p agadre
# CSP243683: Remove the SVP_SUPPORT flag. The ICAM_SUPPORT flasg will now
# control both ICAM and SVP.
# 
# cnovak_NDS_HDI4_M3/16   7/9/09 2:00p cnovak
# CSP239740: Reverse previous change. SVP_SUPPORT should be disabled by
# default.
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/10   6/30/09 12:53p agadre
# CSP239740: Enable SVP support be default as it is required during
# prouduction test to verify that the SVP personalization data has been
# written.
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/9   6/24/09 9:55a agadre
# CSP238889: Also change
# 1) the ICAM_SUPPORT  option to "?=" instead of ":=".
# 2) the SVP_SUPPORT  option to "?=" instead of ":=".
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/8   6/24/09 9:45a agadre
# CSP238889: Enable ICAM_SUPPORT by default.
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/7   6/4/09 10:11a agadre
# CSP234424: Add ENABLE_XVD_UART to the configuration. This is used by
# the platform.inc file to convert to NEXUS_ENABLE_XVD_UART.
# 
# cnovak_NDS_HDI4_M3/12   4/29/09 10:28a cnovak
# CSP226246: Add TEXT_START_ADDRESS
# 
# cnovak_NDS_HDI4_M3/10   4/27/09 11:28a cnovak
# CSP225970: Set configurable compiler optimization to "2". Overrides the
# Nexus default of "s".
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/4   4/24/09 12:51p agadre
# CSP225299: Add SVP_SUPPORT to allow ICAM only compile.
# 
# cnovak_NDS_HDI4_M3/9   4/1/09 5:07p cnovak
# CSP220194: Add additional Raptor configuration settings.
# 
# NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   3/22/09 10:47p ksk
# CSP196178: To port hdici to nexus
# 
# NDS_HDI4_M3_Int/M3_NDS_HDI4/1   12/24/08 1:49p agadre
# CSP200759: The RAP_SRC_SUPPORT needs to be turned on for audio to work.
# Set RAP_SRC_SUPPORT        := y
# 
# cnovak_NDS_HDI4_M3/6   12/11/08 5:35p cnovak
# CSP180387: Testing ICAM support.
# 
# cnovak_NDS_HDI4_M3/5   12/11/08 12:58p cnovak
# CSP179518: RAP_SRC_SUPPORT must be set to 'y'.
# 
# cnovak_NDS_HDI4_M3/4   12/10/08 2:28p cnovak
# CSP174702: Add additional build rules.
# 
# cnovak_NDS_HDI4_M3/3   11/19/08 11:06a cnovak
# CSP180387: Add ICAM_SUPPORT, currently set to "n"
# 
# cnovak_NDS_HDI4_M3/2   11/17/08 5:32p cnovak
# CSP174702: Add HDI4_BOARD
# 
# cnovak_NDS_HDI4_M3/1   9/19/08 5:28p cnovak
# CSP174702: New build rules
# 
############################################################################

Q_ := @

#
# Configuring our Nexus/Magnum build
#
HDI4_BOARD             ?= 97358

PLATFORM               := 97358
BCHP_CHIP              := 7358
BCHP_VER               ?= A1
OS                     := ucos
OPTIMIZER_LEVEL        := 2
TEXT_START_ADDRESS     := 0x80010000
MODE				   := driver
# 
# This define is used in two places:
# 1) In bspcfg.c to define the size of the driver memory
# 2) In reset.s to define the initial stack pointer (sp). 
# The two must be synchronized, and this is a simple way to do it. 
# 
STACK_START_ADDRESS    := 0x84000000

ICAM_SUPPORT           ?= n
DVBCI_SUPPORT          ?= n
PVR_SUPPORT            := n
BVDC_MACROVISION       := y

NSK2_SUPPORT           := n
NSK2_ECM_SUPPORT       := n
NSK2_EMM_SUPPORT       := n
NSK2_SMARTCARD_SUPPORT := n
CUST                   :=

BDSP_AC3_SUPPORT        := n 
BDSP_DDP_SUPPORT        := n
BDSP_MPEG_SUPPORT       := y
BDSP_DDP_TO_AC3_SUPPORT := n
BDSP_AACSBR_SUPPORT     := y
BDSP_SRC_SUPPORT        := y
BDSP_WMAPRO_SUPPORT     := n
BDSP_WMA_SUPPORT        := n
BDSP_DTSENC_SUPPORT     := n
BDSP_DSOLA_SUPPORT      := n
BDSP_DRA_PASSTHRU_SUPPORT := n
BDSP_MS10_SUPPORT=n
BDSP_MS11_SUPPORT=n

HDMI_DDP_PASSTHROUGH	:= n
POWERSTANBY_SUPPORT	:= n
NEXUS_DVB_CI_SUPPORT   	:= n
ENABLE_XVD_UART		:= n
NEXUS_USE_MSGLIB	:= n
NEXUS_SERVER_SUPPORT	:= n
NETACCEL_SUPPORT	:= n
PLAYBACK_IP_SUPPORT	:= n
NEXUS_MPOD_SUPPORT	:= n

HDI7358_PWM_SUPPORT		:= n
HDI7358_IRB_SUPPORT		:= n
HDI7358_INPUTCAP_SUPPORT	:= n
HDI7358_SPI_SUPPORT		:= n
HDI7358_SIMPLEDEC_SUPPORT	:= n
HDI7358_SURFACECOM_SUPPORT	:= n
HDI7358_SYNCCHANNEL_SUPPORT	:= n





