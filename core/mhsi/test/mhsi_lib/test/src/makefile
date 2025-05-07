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
#  Description  :  Script to compile and create library for mhsi component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#                                       this component
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_ROOT                             Root of cygwin drive
#
##############################################################################

##########################################################
##		Component include path and build options    	 #
##########################################################

include $(NDS_ROOT)/build.mk

SOURCE_OFFSET:=$(MHSI_TESTAPP_ROOT)/src

COMPONENT_NAME:=test

##########################################################
##		Header files include path					 	 #
##########################################################

COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_INC_OTH)
COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_API_4_0)
COMPONENT_INCLUDE_PATHS+=$(PLATFORM_HEADER_ROOT_INC)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_INC_FOLDER)

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDINT)
endif
ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDBOOL)
endif

COMPONENT_INCLUDE_PATHS+=$(MHSI_INC_FOLDER)
COMPONENT_INCLUDE_PATHS+=$(MHSI_INC_FOLDER_CC_INC)
COMPONENT_INCLUDE_PATHS+=$(MHSI_INC_FOLDER_QC_INC)
COMPONENT_INCLUDE_PATHS+=$(BINXML_ROOT_FOLDER_INC)
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER_INC)
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)/port
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)/src

COMPONENT_INCLUDE_PATHS+=$(MHSI_TESTAPP_ROOT)/src/cunit/inc/
COMPONENT_INCLUDE_PATHS+=$(MHSI_TESTAPP_ROOT)/src/cunit/code/
COMPONENT_INCLUDE_PATHS+=$(MHSI_TESTAPP_ROOT)/src/mhc_mock/
COMPONENT_INCLUDE_PATHS+=$(MHSI_TESTAPP_ROOT)/src/mhsi_test/
COMPONENT_INCLUDE_PATHS+=$(MHSI_TESTAPP_ROOT)/inc/
COMPONENT_INCLUDE_PATHS+=$(MHSI_TESTAPP_ROOT)/src
COMPONENT_INCLUDE_PATHS+=$(MHSI_TESTAPP_ROOT)/src/zlib
##################################################################
##		Compilation control flags to enable/disable a  feature 	 #
##################################################################

COMPONENT_CC_DEFINES:=
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=BINXML_DEBUG_LEVEL=0
COMPONENT_CC_DEFINES+=MHC_FS_POSIX_SUPPORTED=1
COMPONENT_CC_DEFINES+=MOCK_PTHREAT_SUPPORT=1

##############################################
##		Included the component source files  #
##############################################

include $(SOURCE_OFFSET)/src.mk

#########################################################
##		Included make file to build the component objs  #
#########################################################

include $(NDS_ROOT)/mak.mk

###################
# End of Makefile #
###################

