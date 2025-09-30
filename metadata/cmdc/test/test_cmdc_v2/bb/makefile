#############################################################################
#  Copyright (c) 2011  : NDS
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
#  Description  :  Script to compile SIM dvb plugin engine C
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
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := test_cmdc_v2_bb
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include src.mk

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************
COMPONENT_SOURCE_LIBRARIES :=
COMPONENT_SOURCE_LIBRARIES += cmdc
COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += systemutil_common
COMPONENT_SOURCE_LIBRARIES += systemutil_xml
COMPONENT_SOURCE_LIBRARIES += systemconfig
COMPONENT_SOURCE_LIBRARIES += diag_log

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS :=

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/cmdc/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/cmdc/src/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/cmdc/test/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/cmdc/test/test_cmdc_v2/bb/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/misc_libraries/cmdc/test/test_cmdc_v2/bb/src
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemutil/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/systemconfig/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/CUnit-2.0-2/CUnit/Headers


#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


