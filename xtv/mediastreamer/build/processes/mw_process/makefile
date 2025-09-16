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
COMPONENT_NAME:=MW_Process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
COMPONENT_OUTPUT_PATH=../processes/$(COMPONENT_NAME)

COMPONENT_C_FILES := main.c
COMPONENT_C_FILES += stubs.c
COMPONENT_C_FILES += msl_srv_mw.c msl_tests_mw.c

COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/processes/mw_process

ifndef LRT_PROC_NAME
export LRT_PROC_NAME:= MW
endif

install:: make_slink all

make_slink:
ifeq ($(findstring WITH_LABRAT,$(PROJECT_DEFINES)),WITH_LABRAT)	
	`if [ -d $(NDS_ROOT)/components/tests/labrat/src/target/engine$(LRT_PROC_NAME) ]; then rm $(NDS_ROOT)/components/tests/labrat/src/target/engine$(LRT_PROC_NAME); fi; ln -s $(NDS_ROOT)/components/tests/labrat/src/target/engine $(NDS_ROOT)/components/tests/labrat/src/target/engine$(LRT_PROC_NAME)`
endif

include $(NDS_ROOT)/processes/mw_process/msl_components.mk

ifeq (FILLDISK,$(findstring FILLDISK,$(PROJECT_DEFINES)))
#MSL	COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/tools/nds/filldisk
#MSL    COMPONENT_SOURCE_LIBRARIES+=filldisk
endif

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

include $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/libraries_mw.mk

endif

#Add VGV (VGVDRM) libraries 
#in case the setup is UPC we want to use the drm libs even if DRM_NDS is not defined

ifeq ("$(NDS_VGV_PROJECT)","upc")
	VGC_PLATFORM_LIB_PREFIX=$(PLATFORM_LIB_PREFIX)
	VGC_PLATFORM_LIB_SUFFIX=$(PLATFORM_LIB_SUFFIX)
	ifndef NDS_BUILD_TYPE_vgv
		NDS_BUILD_TYPE_vgv=$(NDS_BUILD_TYPE_DEFAULT)
	endif 
	COMPONENT_SOURCE_LIBRARIES+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_vgv)/$(VGC_PLATFORM_LIB_PREFIX)vgcdrm$(VGC_PLATFORM_LIB_SUFFIX)
	COMPONENT_PREBUILT_OBJECTS+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_vgv)/$(VGC_PLATFORM_LIB_PREFIX)vgcdrm$(VGC_PLATFORM_LIB_SUFFIX)

endif

# MSCQ1089462: work around CDI_INC / ioctl_magic.h mismatch. Added 18/9/12
ifneq ($(NDS_PLATFORM), COGECO_ARRISMG6325_BCM3325_LNUX_01)
ifneq ($(NDS_PLATFORM), COGECO_ARRISMP2100_BCM7418_LNUX_01)
        COMPONENT_CC_OPTIONS_ADD+= -Werror
endif
endif

include $(NDS_ROOT)/process.mk
