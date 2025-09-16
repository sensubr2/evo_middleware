# Copyright (c) NDS Limited 2006
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# NDS Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with NDS Limited.
# Use of this material without an express licence from NDS Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.

#
# CAUTION: This makefile should not be updated without the approval of the
# GM product team.
#
##############################################################################
COMPONENTS_DIR:=$(NDS_ROOT)/components
COMPONENT_NAME:=CA_Process
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
COMPONENT_OUTPUT_PATH=../processes/$(COMPONENT_NAME)

COMPONENT_C_FILES := main.c
COMPONENT_C_FILES += msl_labrat_ca.c

ifndef LRT_PROC_NAME
export LRT_PROC_NAME:= CA
endif

install:: make_slink all

make_slink:
ifeq ($(findstring WITH_LABRAT,$(PROJECT_DEFINES)),WITH_LABRAT)	
	`if [ -d $(NDS_ROOT)/components/tests/labrat/src/target/engine$(LRT_PROC_NAME) ]; then rm $(NDS_ROOT)/components/tests/labrat/src/target/engine$(LRT_PROC_NAME); fi; ln -s $(NDS_ROOT)/components/tests/labrat/src/target/engine $(NDS_ROOT)/components/tests/labrat/src/target/engine$(LRT_PROC_NAME)`
endif

COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/processes/cakernel_process

include $(NDS_ROOT)/processes/cakernel_process/msl_components.mk

ifeq ($(NDS_PLATFORM),PACE_BCM_MIPS4K_LNUX_GPVR_01)
CAKERNEL_PROJECT_DEFINES += _XOPEN_SOURCE=600
CAKERNEL_PROJECT_DEFINES += P7401
endif



#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=
COMPONENT_CC_OPTIONS_ADD    :=
COMPONENT_CC_OPTIONS_REMOVE :=

# For CA_CONAX & CA_VIDEOGUARD, we have 'standard' vgv libs to encapsulate 
# the CA kernel. For CA_NAGRA or no-CA we don't want these.
VGV_BASED_CA := NO#
ifeq (FUSION_CA_VIDEOGUARD_SUPPORTED, $(filter FUSION_CA_VIDEOGUARD_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
VGV_BASED_CA := YES#
endif
ifeq (FUSION_CA_CONAX_SUPPORTED, $(filter FUSION_CA_CONAX_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
VGV_BASED_CA := YES#
endif

# Link VGV libs also id DRM is to be used
ifeq (DRM_VIDEOGUARD, $(filter DRM_VIDEOGUARD, $(FUSION_PROFILE_DEFINES)))
VGV_BASED_CA := YES#
endif

ifeq (YES, $(VGV_BASED_CA))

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
#   NDS_BUILD_TYPE_vgv=debug	
#endif

   include $(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/libraries_ca.mk

   ifndef NDS_BUILD_TYPE_carange
      NDS_BUILD_TYPE_carange=$(NDS_BUILD_TYPE_DEFAULT)
   endif

# WP2161.1 - CA_CONAX does not use carange.
ifeq (, $(filter FUSION_CA_CONAX_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
   ifeq ($(COMPONENTS_DIR)/media_services/msm/src/carange,$(wildcard $(COMPONENTS_DIR)/media_services/msm/src/carange))
      COMPONENT_SOURCE_LIBRARIES+=carange
   else
      COMPONENT_SOURCE_LIBRARIES+=$(COMPONENTS_DIR)/../libraries/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/media_services/msm/carange/$(NDS_BUILD_TYPE_carange)/libcarange.a
      COMPONENT_PREBUILT_OBJECTS+=$(COMPONENTS_DIR)/../libraries/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/components/media_services/msm/carange/$(NDS_BUILD_TYPE_carange)/libcarange.a
   endif
endif

endif

# For UPC, we have special vgvdrm libs to do DRM, and a separate
# fully-fledged CA component for Nagra CA.
ifeq ("$(NDS_VGV_PROJECT)","upc")
	ifeq (DRM_NDS, $(filter DRM_NDS, $(FUSION_PROFILE_DEFINES)))
		VGC_PLATFORM_LIB_PREFIX=$(PLATFORM_LIB_PREFIX)
		VGC_PLATFORM_LIB_SUFFIX=$(PLATFORM_LIB_SUFFIX)

		ifndef NDS_BUILD_TYPE_vgv
			NDS_BUILD_TYPE_vgv=$(NDS_BUILD_TYPE_DEFAULT)
		endif 
		COMPONENT_SOURCE_LIBRARIES+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_vgv)/$(VGC_PLATFORM_LIB_PREFIX)vgcdrm_ca$(VGC_PLATFORM_LIB_SUFFIX)
		COMPONENT_PREBUILT_OBJECTS+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_vgv)/$(VGC_PLATFORM_LIB_PREFIX)vgcdrm_ca$(VGC_PLATFORM_LIB_SUFFIX)

		COMPONENT_SOURCE_LIBRARIES+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_vgv)/$(VGC_PLATFORM_LIB_PREFIX)vgvdrm$(VGC_PLATFORM_LIB_SUFFIX)
		COMPONENT_PREBUILT_OBJECTS+=$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/src/$(NDS_PLATFORM)/$(NDS_PLATFORM_ENDIAN)/$(NDS_BUILD_TYPE_vgv)/$(VGC_PLATFORM_LIB_PREFIX)vgvdrm$(VGC_PLATFORM_LIB_SUFFIX)
	endif # DRM_NDS
endif 

include $(NDS_ROOT)/process.mk
