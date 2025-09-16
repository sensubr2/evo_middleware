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
#  Description  :  Script to compile the middleware process for MSL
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

COMPONENTS_DIR:=$(NDS_ROOT)/components
COMPONENT_NAME:=MS_Process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
COMPONENT_OUTPUT_PATH=../processes/$(COMPONENT_NAME)

COMPONENT_C_FILES := main.c

COMPONENT_SOURCE_LIBRARIES += dunash_target_lib
COMPONENT_INCLUDE_PATHS += $(NDS_BUILD_ROOT)/dunash/gen/out
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/tests/dunash/dunash/rpc/inc


COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/processes/ms_process

install:: make_slink all

make_slink:

include $(NDS_ROOT)/processes/ms_process/msl_components.mk

include $(NDS_ROOT)/process.mk
