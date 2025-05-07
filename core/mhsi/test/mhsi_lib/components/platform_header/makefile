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
#  Description  :  Script to compile the platform headers source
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

SOURCE_OFFSET:=$(PLATFORM_HEADER_ROOT)/

##########################################################
##		Header files include path					 	 #
##########################################################

COMPONENT_INCLUDE_PATHS:=

COMPONENT_INCLUDE_PATHS+=$(PLATFORM_HEADER_ROOT)/inc
COMPONENT_INCLUDE_PATHS+=$(PLATFORM_HEADER_ROOT)/src/inc

COMPONENT_NAME:=platform_header

include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/mak.mk

###################
# End of makefile #
###################
