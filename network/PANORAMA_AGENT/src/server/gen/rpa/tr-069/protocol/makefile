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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  builder of RMF Server library
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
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
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := jungo_pkg

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ../../../../pan_build_options.mk

NDS_CODE_ORIGIN=TI


#**********************************************************
# src.mk contains a list of .c source files for a component
#**********************************************************
include src.mk
include ../../../common_defs.mk

ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/libraries.mk
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/gen/libraries.mk
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/gen/rpa/tr-069/libraries.mk
endif
	

COMPONENT_INCLUDE_PATHS += ./
COMPONENT_INCLUDE_PATHS += ../
COMPONENT_INCLUDE_PATHS += ./
COMPONENT_INCLUDE_PATHS += ./dslhome
COMPONENT_INCLUDE_PATHS += ./dslhome/main
COMPONENT_INCLUDE_PATHS += ./include
COMPONENT_INCLUDE_PATHS += ./main
COMPONENT_INCLUDE_PATHS += ./util

#FIXME
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/panorama_test/mongoose
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/expat/inc

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/http/inc/
COMPONENT_CC_DEFINES += CC_FOR_BUILD
COMPONENT_CC_DEFINES += _LIBC_REENTRANT
COMPONENT_CC_DEFINES += ENTITY_ID=LOG_ENTITY_DSLHOME
COMPONENT_CC_DEFINES += _BSD_SOURCE
COMPONENT_CC_DEFINES += str_alloc=cwmp_str_alloc

ifeq ($(PAN_MK_CFG_SUPPORT_ADD_REMOVE_OBJECT_RPC), YES)
COMPONENT_CC_DEFINES+=PAN_CFG_SUPPORT_ADD_REMOVE_OBJECT_RPC
endif

ifeq ($(PAN_MK_CFG_SUPPORT_FILE_TRANSFER_RPC), YES)
COMPONENT_CC_DEFINES+=PAN_CFG_SUPPORT_FILE_TRANSFER_RPC
endif

#SSL
ifneq ($(PAN_USE_SSL), NO)
ROOT_DIR=$(NDS_ROOT)/components/panorama_agent/src/gen/rpa/tr-069/openssl

COMPONENT_INCLUDE_PATHS+=$(ROOT_DIR)
COMPONENT_INCLUDE_PATHS+=$(ROOT_DIR)/crypto
COMPONENT_INCLUDE_PATHS+=$(ROOT_DIR)/crypto/idea
COMPONENT_INCLUDE_PATHS+=$(ROOT_DIR)/include

#SSL
ifeq ($(NDS_PLATFORM_ENDIAN), BigEndian)
	COMPONENT_CC_DEFINES += B_ENDIAN
endif	

ifeq ($(NDS_PLATFORM_ENDIAN), LittleEndian)
	COMPONENT_CC_DEFINES += L_ENDIAN
endif	

ifeq ($(NDS_PLATFORM_ENDIAN), )
	COMPONENT_CC_DEFINES += L_ENDIAN
endif	
COMPONENT_CC_DEFINES += OPENSSL_THREADS _REENTRANT TERMIO
COMPONENT_CC_DEFINES += PAN_USE_SSL
endif

# space seperated list of platforms where nonnull attribute shouldn't be used
NO_NONNULL_ATTRIBUTE := VFG_SAGEM_ST7105_LNUX_01

ifeq ($(findstring $(NDS_PLATFORM), $(NO_NONNULL_ATTRIBUTE)),"")
	COMPONENT_CC_DEFINES += HAVE_ATTRIBUTE_NONNULL=1
endif

#*********************************************************
# Libraries (identified by a logical name) that this 
# component needs to link into a final executable.
#*********************************************************


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


