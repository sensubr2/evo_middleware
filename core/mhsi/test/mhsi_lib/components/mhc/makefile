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
#  Description  :  Script to compile catalog component C
#                  sources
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_ROOT                             Root directory
#
##############################################################################

##########################################################
##		Component include path and build options    	 #
##########################################################

include $(NDS_ROOT)/build.mk

SOURCE_OFFSET:=src/
COMPONENT_NAME:=mhc

##########################################################
##		Header files include path					 	 #
##########################################################

COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_INC_OTH)
COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_API_4_0)
COMPONENT_INCLUDE_PATHS+=$(PLATFORM_HEADER_ROOT_INC)

COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)/inc
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)/src
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER_PORT)

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER_PORT_FUSION)
else
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER_PORT_EVOLUTION)
endif

COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_INC_FOLDER)

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDINT)
endif
ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDBOOL)
endif

ifneq (used, $(BUILD_TEST_APPLICATION))
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_CYG_INFRA)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_CYG_KERNEL)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_PKGCONF)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_SYS)
endif

##################################################################
##		Compilation control flags to enable/disable a  feature 	 #
##################################################################

COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT

ifeq ($(FEATURE_BFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=MHC_FS_BFS_SUPPORTED
endif

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(MHC_DEBUG_LEVEL)
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

ifeq (used, $(BUILD_TEST_APPLICATION))
COMPONENT_CC_DEFINES +=BUILD_TEST_APPLICATION
endif

COMPONENT_CC_DEFINES+=MHC_FS_POSIX_SUPPORTED

##############################################
##		Included the component source files  #
##############################################

include src.mk

#########################################################
##		Included make file to build the component objs  #
#########################################################

include $(NDS_ROOT)/mak.mk

###################
# End of makefile #
###################
