#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  module.mk
#  Version      :
#  Author       :  Kannan Vellaiah
#  Type of file :  makefile
#  Description  :  Make file contains sub-modules directory details
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_ROOT                             Root directory
#
##############################################################################

##############################################################################
### Control commands
##############################################################################

MAK_DIR := @mkdir
MAK_MOV := @mv
MAK_CP 	:= @cp
PWD		:= pwd

## For GCC use win32 option
ifeq ($(TARGET_MACHINE),win32)
CC_FLAG := gcc
CC_AR_FLAG := $(AR)
TOOLSET_INCLUDE :=
C_OPTION :=
else
CC_FLAG := arm-eabi-gcc
CC_AR_FLAG := arm-eabi-ar
C_OPTION := -mcpu=cortex-m3 -mthumb -nostdlib -O2 -Wall -ffunction-sections -fdata-sections -g -O2
TOOLSET_INCLUDE :=
##TOOLSET_INCLUDE := $(TOOLS_ROOT)/usr/include/ $(TOOLS_ROOT)/usr/include/sys
endif

##############################################################################
### Buid Option control
##############################################################################

NDS_BUILD_TYPE 		:=$(BUILD_TYPE)
NDS_BUILD_SYSTEM	:=FUSION

DRIVERS_API	:= hdi
NDS_HOST	:= $(NDS_HOST)

CMCF_INC_STDINT := unused
CMCF_INC_STDBOOL := unused

PREFIX_LIB 	:=lib
OBJ_DIR		:=objs

COMPONENT_OFFSET := components

DYNAMIC_HEADER_FILE :=

#########################################
##          MHSI source directories		#
#########################################

MHSI_ROOT_FOLDER	:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/mhsi
MHSI_INC_FOLDER		:=$(MHSI_ROOT_FOLDER)/inc

MHSI_INC_FOLDER_CC_INC	:=$(MHSI_ROOT_FOLDER)/cc/inc
MHSI_INC_FOLDER_CC_SRC	:=$(MHSI_ROOT_FOLDER)/cc/src

MHSI_INC_FOLDER_QC_INC	:=$(MHSI_ROOT_FOLDER)/qc/inc
MHSI_INC_FOLDER_QC_SRC	:=$(MHSI_ROOT_FOLDER)/qc/src
MHSI_INC_FOLDER_QC_SRC_MOCK	:=$(MHSI_ROOT_FOLDER)/qc/src/mock

OBJS_MHSI				:=$(MHSI_ROOT_FOLDER)/$(OBJ_DIR)

MHSI_SEARCH_ENGINE:=unused

#########################################
##          MHC source directories		#
#########################################

MHC_ROOT_FOLDER		:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/mhc
MHC_ROOT_FOLDER_INC	:=$(MHC_ROOT_FOLDER)/inc

MHC_ROOT_FOLDER_PORT	:=$(MHC_ROOT_FOLDER)/port

MHC_ROOT_FOLDER_PORT_EVOLUTION	:=$(MHC_ROOT_FOLDER)/port/evolution
MHC_ROOT_FOLDER_PORT_FUSION		:=$(MHC_ROOT_FOLDER)/port/fusion

OBJS_MHC	:=$(MHC_ROOT_FOLDER)/$(OBJ_DIR)

#########################################
##          CMCF source directories		#
#########################################

CMCF_ROOT_FOLDER		:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/cmcf
CMCF_ROOT_INC_FOLDER	:=$(CMCF_ROOT_FOLDER)/inc

CMCF_ROOT_STDINT_INC_HDI	:=$(CMCF_ROOT_FOLDER)/inc/hdi/
CMCF_ROOT_STDINT_INC_STDINT	:=$(CMCF_ROOT_FOLDER)/inc/sysinc/stdint

CMCF_ROOT_STDINT_INC_STDBOOL	:=$(CMCF_ROOT_FOLDER)/inc/sysinc/stdbool
CMCF_ROOT_STDINT_INC_HDI_CFG	:=$(CMCF_ROOT_FOLDER)/inc/hdi/config

OBJS_CMCF		:=$(CMCF_ROOT_FOLDER)/$(OBJ_DIR)
COMMON_INCDIR	:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/inc/common_h

#########################################
##          BINXML source directories	#
#########################################

BINXML_ROOT_FOLDER		:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/binxml
BINXML_JAR_LIB			:=$(BINXML_ROOT_FOLDER)/src/binxml_src/Libraries
BINXML_ROOT_FOLDER_INC	:=$(BINXML_ROOT_FOLDER)/inc
OBJS_BINXML				:=$(BINXML_ROOT_FOLDER)/$(OBJ_DIR)

#########################################
##          PLATFORM source directories	#
#########################################

PLATFORM_HEADER_ROOT		:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/platform_header
PLATFORM_HEADER_ROOT_INC	:=$(PLATFORM_HEADER_ROOT)/inc

OBJS_PLATFORM_HEADER	:=$(PLATFORM_HEADER_ROOT)/$(OBJ_DIR)

#########################################
##          INCLUDE source directories	#
#########################################


ROOT_INCDIR_API_4_0	:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/inc/api_4_0/inc
ROOT_INCDIR_INC_OTH	:=$(NDS_ROOT)/$(COMPONENT_OFFSET)/inc/inc-oth

#########################################
##          CU Test source directories	#
#########################################

MHSI_TESTAPP_ROOT	:=$(NDS_ROOT)/test
OBJS_TESTAPP		:= $(MHSI_TESTAPP_ROOT)/$(OBJ_DIR)

#########################################
##          MOCK source directories	#
#########################################
OBJS_MOCK_ROOT	:=$(NDS_ROOT)/mock
OBJS_MOCK		:=$(OBJS_MOCK_ROOT)/$(OBJ_DIR)

#########################################
##          API directories				#
#########################################

COMPONENT_API_ROOT :=$(NDS_ROOT)/$(COMPONENT_OFFSET)/api
COMPONENT_API_OBJS :=$(COMPONENT_API_ROOT)/$(OBJ_DIR)

#########################################
##          SMiT inc directories		#
#########################################

COMPONENT_SMIT_ROOT_PATH := $(NDS_ROOT)/smit
COMPONENT_SMIT_INC_OFFSET := $(COMPONENT_SMIT_ROOT_PATH)/inc

COMPONENT_SMIT_INC_CAMCELL :=$(COMPONENT_SMIT_INC_OFFSET)/camcell
COMPONENT_SMIT_INC_HAL_INC :=$(COMPONENT_SMIT_INC_OFFSET)/hal

COMPONENT_SMIT_INC_OS :=$(COMPONENT_SMIT_INC_OFFSET)/os
COMPONENT_SMIT_INC_OS_ASM :=$(COMPONENT_SMIT_INC_OS)/asm
COMPONENT_SMIT_INC_OS_SYS :=$(COMPONENT_SMIT_INC_OS)/sys

COMPONENT_SMIT_INC_OS_CYG 			:=$(COMPONENT_SMIT_INC_OS)/cyg
COMPONENT_SMIT_INC_OS_CYG_CRC		:=$(COMPONENT_SMIT_INC_OS_CYG)/crc
COMPONENT_SMIT_INC_OS_CYG_ERROR		:=$(COMPONENT_SMIT_INC_OS_CYG)/error
COMPONENT_SMIT_INC_OS_CYG_COMPRESS	:=$(COMPONENT_SMIT_INC_OS_CYG)/compress
COMPONENT_SMIT_INC_OS_CYG_FILEIO	:=$(COMPONENT_SMIT_INC_OS_CYG)/fileio
COMPONENT_SMIT_INC_OS_CYG_HAL		:=$(COMPONENT_SMIT_INC_OS_CYG)/hal
COMPONENT_SMIT_INC_OS_CYG_INFRA		:=$(COMPONENT_SMIT_INC_OS_CYG)/infra
COMPONENT_SMIT_INC_OS_CYG_IO		:=$(COMPONENT_SMIT_INC_OS_CYG)/io
COMPONENT_SMIT_INC_OS_CYG_KERNEL	:=$(COMPONENT_SMIT_INC_OS_CYG)/kernel
COMPONENT_SMIT_INC_OS_CYG_POSIX		:=$(COMPONENT_SMIT_INC_OS_CYG)/posix

COMPONENT_SMIT_INC_OS_CYG_LIBC :=$(COMPONENT_SMIT_INC_OS_CYG)/libc
COMPONENT_SMIT_INC_OS_CYG_LIBC_SETJMP :=$(COMPONENT_SMIT_INC_OS_CYG_LIBC)/setjmp

COMPONENT_SMIT_INC_OS_LINUX :=$(COMPONENT_SMIT_INC_OS)/linux

COMPONENT_SMIT_INC_OS_PKGCONF :=$(COMPONENT_SMIT_INC_OS)/pkgconf


###################
# End of makefile #
###################

