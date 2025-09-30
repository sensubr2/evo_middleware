#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
#  ##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile ...
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version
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
#  DAI_ROOT                             Root directory
#
##############################################################################

#*********************************************************
# List of make files to be included.
#*********************************************************
include $(DAI_ROOT)/test/iris-impl-test-libraries-path.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=irisw-iris-sdk-mock

#*********************************************************
# List of files to be compiled.
#*********************************************************
include src.mk

#*********************************************************
# Compiler defines for this component
#*********************************************************

#*********************************************************
# List of libraries required by this component:
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/inc

ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
ifeq (,$(strip $(LIBIRIS_DIR)))
    $(error "LIBIRIS_DIR must be set")
endif
COMPONENT_INCLUDE_PATHS+=$(LIBIRIS_DIR)/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dai-sdk-evo/inc
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(DAI_BUILD_SYSTEM_DIR)/library.mk

##################################################################
# End of File.
##################################################################

