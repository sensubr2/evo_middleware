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
COMPONENT_NAME := panorama_tr069

# This include must be right after the component name.
# note: changed to support non-fusion build systems
include ../../../pan_build_options.mk

NDS_CODE_ORIGIN=TI


#**********************************************************
# src.mk contains a list of .c source files for a component
#**********************************************************
include src.mk
include ../../common_defs.mk

ifeq ($(USE_EMAKE), YES)
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/libraries.mk
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/gen/libraries.mk
include $(NDS_ROOT)/components/PANORAMA_AGENT/src/server/gen/rpa/tr-069/libraries.mk
endif


COMPONENT_INCLUDE_PATHS += ./
COMPONENT_INCLUDE_PATHS += ../
COMPONENT_INCLUDE_PATHS += ./protocol/
COMPONENT_INCLUDE_PATHS += ./protocol/dslhome
COMPONENT_INCLUDE_PATHS += ./protocol/dslhome/main
COMPONENT_INCLUDE_PATHS += ./protocol/include
COMPONENT_INCLUDE_PATHS += ./protocol/main
COMPONENT_INCLUDE_PATHS += ./protocol/util

#FIXME
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/panorama_test/common/mongoose
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/expat/inc

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/misc_libraries/http/inc/
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_notification_services)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_rnc)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_AppEngine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


