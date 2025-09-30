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
#  Symbols used for configuration must be defined to "yes" in order to take effect
#  -------------------------------------------------------------------------------
#  Name                                 Description
#  ----                                 -----------
#  PAN_MK_CFG_RPA_069			TR-069 RPA functionality
#
##############################################################################

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := xmlrpc

# This include must be right after the component name
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

NDS_CODE_ORIGIN=TI

#**********************************************************
# src.mk contains a list of .c source files for a component
#**********************************************************
include src.mk

#*********************************************************
# Libraries (identified by a logical name) that this 
# component needs to link into a final executable.
#*********************************************************

COMPONENT_INCLUDE_PATHS += .

COMPONENT_INCLUDE_PATHS += include 
COMPONENT_INCLUDE_PATHS += util/include
COMPONENT_INCLUDE_PATHS += rpc
COMPONENT_INCLUDE_PATHS += ../../libxml2/inc/libxml2
COMPONENT_CC_DEFINES += _UNIX 
ifeq ($(PAN_MK_MW), android)
	DEFS=$(filter-out, LIBXML_ICONV_ENABLED, $(COMPONENT_CC_DEFINES))
	override COMPONENT_CC_DEFINES:=$(DEFS) 
	override COMPONENT_CC_DEFINES+=S_IWRITE=S_IRUSR S_IREAD=S_IWUSR
endif
$(info COUCOU $(COMPONENT_CC_DEFINES))

#_BSD_SOURCE

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

VAR=$(LOCAL_PLATFORM_CC_FLAGS)
override LOCAL_PLATFORM_CC_FLAGS:=$(shell echo $(VAR) | awk '{for (i = 1; i <= NF; i ++) { if ($$i ~ /_XOPEN_SOURCE/) {continue;} else {print $$i}}}')


###################
# End of makefile #
###################


