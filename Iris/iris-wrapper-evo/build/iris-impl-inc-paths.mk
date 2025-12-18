#############################################################################
#  Copyright (c) 2022  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  This makefile appends 'COMPONENT_INCLUDE_PATHS' with all the
#                  common include paths required by code in this component.
#                  It is preferable to have all the middleware include paths in
#                  this file so that it is easy to see all the dependencies.
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  IRIS_IMPL_DIR                        Path to 'iris-impl' set by top
#                                       level build system specific makefile.
#  COMPONENTS_DIR                       Path to 'components' directory in evo
#                                       middleware. This is required to access
#                                       required evo middleware headers.
#
##############################################################################

#*********************************************************
# Include paths for this component
#*********************************************************

# Include all IRIS-IMPL interfaces
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/inc
COMPONENT_INCLUDE_PATHS+=$(IRIS_IMPL_DIR)/src/inc


# Include all IRIS-SDK API and MPL interface header paths
ifeq ($(strip $(IRIS_CLIENT_PLUGIN_ARCH)), used)
ifeq (,$(strip $(LIBIRIS_DIR)))
    $(error "LIBIRIS_DIR must be set")
endif
COMPONENT_INCLUDE_PATHS+=$(LIBIRIS_DIR)/inc
COMPONENT_INCLUDE_PATHS+=$(LIBIRIS_DIR)/src/iris-mpl/inc
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dai-sdk-evo/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/dai-sdk-evo/src/dai-sdk-port/dai-sdk-mpl/inc
endif


# EVOLUTION interfaces used to support IRIS MPL BASEINFRA functional group
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)            # for systemtime.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)      # for ca_core.h


# EVOLUTION interfaces used to support IRIS MPL LIVE AV Viewing functional group
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)   # for api_dai_sdk.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap) # for ucos.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)  # for xconn.h database.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)   # for hditype.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/evo_middleware/core/core_4_0/core_iris_wrapper

# XTV has a type.h which defines TRUE using enum so we want XTV to be after hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)    # for xt_t048.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../../../evo_middleware/xtv/xinc                       # for xtvtypes.h used by xt_t048.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ciscosafec)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/demux/inc  # for shim_dmx_interface.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/iris_wrapper/live/inc # for IRIS specific SWTSP/SWESP Shim headers

# Dependent header includes for notification services mpl layer
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/inc

# Persistance Storage MPL Dependent header Includes
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_psclite)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_storage_util)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_storage_util)/src/nvram/code/nvmapper/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/../projects/$(CUSTOMER)/$(TARGET)


# EVOLUTION interfaces used by IRIS-IMPL for its internal operation
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)

# for 'nds/xstd.h' needed by cmcf_evolution systemconfig.h
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_FOS)

#Include EXPAT XML parser include path
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/EXPAT/inc

#Include HTTP XML parser include path
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)

#Include XTVFS headers fils added to use xtvdisk.h to retive disk content details
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_xtvser)/xtvfs/inc

# Unit testing defines IRIS_TEST_ONLY_INCLUDE_PATHS to provide path to some
# platform header files and auto-generated middleware includes so include
# them if defined.
# ifdef IRIS_TEST_ONLY_INCLUDE_PATHS
# COMPONENT_INCLUDE_PATHS+=$(IRIS_TEST_ONLY_INCLUDE_PATHS)
# endif

