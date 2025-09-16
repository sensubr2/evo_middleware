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
#  Description  :  Script to compile the SCD process for MSL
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
COMPONENT_NAME:=SCD_Process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
COMPONENT_OUTPUT_PATH=../processes/${COMPONENT_NAME}/

COMPONENT_C_FILES := main.c
COMPONENT_C_FILES += stubs.c
COMPONENT_C_FILES += msl_cunit_scd.c

COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/processes/scd_process

include $(NDS_ROOT)/processes/scd_process/msl_components.mk


ifeq (, $(filter FUSION_CA_NAGRA_SUPPORTED, $(FUSION_PROFILE_DEFINES)))

VGC_PLATFORM_LIB_PREFIX=$(PLATFORM_LIB_PREFIX)
VGC_PLATFORM_LIB_SUFFIX=$(PLATFORM_LIB_SUFFIX)
ifeq ("$(NDS_PLATFORM)","NDS_INTEL_X86_WIN_STBS_02")
  LOCAL_HOST:=$(shell /bin/uname -o)
  ifeq ("GNU/Linux","$(LOCAL_HOST)")
    VGC_PLATFORM_LIB_PREFIX=
    VGC_PLATFORM_LIB_SUFFIX=.lib
  endif
endif
ifndef NDS_BUILD_TYPE_vgv
    NDS_BUILD_TYPE_vgv=$(NDS_BUILD_TYPE_DEFAULT)
endif 

#ifeq ("$(DIAG_ENABLE_ALL_LEVELS)","YES")
#	 NDS_BUILD_TYPE_vgv=debug
#endif

include $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/libraries_scd.mk

endif

include $(NDS_ROOT)/process.mk
