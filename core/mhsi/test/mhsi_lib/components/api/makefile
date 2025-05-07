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

SOURCE_OFFSET:=$(COMPONENT_API_ROOT)/

COMPONENT_NAME:=api

##########################################################
##		Header files include path					 	 #
##########################################################

COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_INC_OTH)
COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_API_4_0)
COMPONENT_INCLUDE_PATHS+=$(PLATFORM_HEADER_ROOT_INC)

COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_CYG_INFRA)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_CYG_KERNEL)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_PKGCONF)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_CAMCELL)

##################################################################
##		Compilation control flags to enable/disable a  feature 	 #
##################################################################

COMPONENT_CC_DEFINES:=

ifeq (used, $(BUILD_TEST_APPLICATION))
COMPONENT_CC_DEFINES +=BUILD_TEST_APPLICATION
endif

COMPONENT_CC_DEFINES +=_DEBUG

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

