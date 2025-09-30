#############################################################################
#  Copyright (c) 2006  : NDS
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
#  Description  :  Generic Server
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

COMPONENT_NAME:=test_server

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

include src.mk
NDS_CODE_ORIGIN=TF


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************

ifeq ($(filter-out NDS_INTEL_X86_WIN_STBS_01 NDS_INTEL_X86_WIN_STBS_02, $(NDS_PLATFORM)),)
    COMPONENT_CC_DEFINES += STBS
endif


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
#COMPONENT_OUTPUT_PATH:=misc_libraries/upnp/test/cunit/src/server/test_server
COMPONENT_OUTPUT_PATH:=misc_libraries/upnp/test/test_server
include $(NDS_ROOT)/process.mk

###################
# End of makefile #
###################

