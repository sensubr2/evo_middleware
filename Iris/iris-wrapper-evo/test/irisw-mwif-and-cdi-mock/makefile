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
# This is to get all defines from project defines.mk
-include $(PROJECT_DEFINES_MK_PATH)

include $(DAI_ROOT)/test/iris-impl-test-libraries-path.mk

include $(IRIS_IMPL_DIR)/build/iris-impl-cc-defines.mk
include $(IRIS_IMPL_DIR)/build/iris-impl-inc-paths.mk
include $(IRIS_IMPL_DIR)/build/iris-impl-compiler-options.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************

COMPONENT_NAME:=irisw-mwif-and-cdi-mock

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
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/inc

# Dependent component headers
# EVOLUTION interfaces being MOCKed
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)   # for apirtc.h, api_dai_sdk.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap) # for ucos.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)  # for xconn.h database.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)   # for type.h, hditype.h
# XTV has a type.h which defines TRUE using enum so we want XTV to be after hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)    # for xt_t048.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../../xinc                    # for xtvtypes.h used by xt_t048.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ciscosafec)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)      # for ca_core.h

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/code/common/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/code/demux/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/code/iris_wrapper/live/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/HDI_CDI_SHIM_2_0/code/iris_wrapper/data/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cdi_proxy/inc
COMPONENT_INCLUDE_PATHS +=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/evo_middleware/core/core_4_0/servmon/code

#Include CDI include path after core_4_0 to avoid conflicting of rtc.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/CDI/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FOS_INC

# IRIS-IMPL component internal headers
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-live/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/iris-mpl/iris-mpl-data/inc

# IRIS-IMPL component test headers
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/test
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/test/irisw-mwif-and-cdi-mock

# Unit testing defines MPL_TEST_ONLY_INCLUDE_PATHS to provide path to some platform
# header files and auto-generated middleware includes so include them if defined.
ifdef MPL_TEST_ONLY_INCLUDE_PATHS
COMPONENT_INCLUDE_PATHS+=$(MPL_TEST_ONLY_INCLUDE_PATHS)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(DAI_BUILD_SYSTEM_DIR)/library.mk

##################################################################
# End of File.
##################################################################

