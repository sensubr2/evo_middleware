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
#  File Name    :  Makefile
#  Version      :
#  Author       :  Vinod Kumar Mishra
#  Type of file :  makefile
#  Description  :  Script to compile AppManager library component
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

##########################################################
##		Component include path and build options    	 #
##########################################################

include $(NDS_ROOT)/build.mk

SOURCE_OFFSET:=

COMPONENT_NAME:=mock

##########################################################
##		Header files include path					 	 #
##########################################################

COMPONENT_INCLUDE_PATHS:=

COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_INC_OTH)
COMPONENT_INCLUDE_PATHS+=$(PLATFORM_HEADER_ROOT_INC)
COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_API_4_0)
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)/inc
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER)/src
COMPONENT_INCLUDE_PATHS+=$(MHC_ROOT_FOLDER_PORT)

COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_INC_FOLDER)
COMPONENT_INCLUDE_PATHS+=$(COMMON_INCDIR)

COMPONENT_CC_DEFINES :=

ifeq ($(TARGET_MACHINE),win32)
COMPONENT_CC_DEFINES +:= MOCK_PTHREAT_SUPPORT=1
else
COMPONENT_CC_DEFINES +:= MOCK_PTHREAT_SUPPORT=0
endif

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

