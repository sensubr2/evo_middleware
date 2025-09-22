COMPONENTS_DIR:= $(NDS_ROOT)/components

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := hdi_nexus

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/core_4_0_libraries.mk

#************************************************************************
# COMPONENT_CC_DEFINES
#************************************************************************

#************************************************************************
# COMPONENT_INCLUDE_PATHS
#************************************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_HDI_CDI_SHIM_2_0)/code/common/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/base
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/include/$(android_ver)/hdi/base
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/include/$(android_ver)/nexus
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/include/$(android_ver)/nexus/base/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/include/$(android_ver)/nexus/base/include/linuxkernel
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/include/$(android_ver)/nxclient

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/include/$(android_ver)/nexus/base
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/include/$(android_ver)/nexus/base/linuxkernel

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cdi_proxy)

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/base
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/board/97358/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/board/common/bsp
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/board/97358/bsp
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/audio
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/demux
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/frontend
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/osd
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/rs232
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/sectn
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/still
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/usrio
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/video
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/hdi_droid
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/hdi_droid/testsuites/av
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/hdi_droid/testsuites/frontend
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi_nexus/hdi_droid/testsuites/demux

ifeq ($(FEATURE_BUILD_MW_AS_SO),used)
COMPONENT_CC_DEFINES+=ENABLE_BUILD_MW_AS_SO
endif

ifeq ($(NEXUS_DRIVER), on)
COMPONENT_CC_DEFINES+=ENABLE_NEXUS_DRIVER
endif

ifeq ($(FEATURE_TMPFS_SUPPORT),used)
COMPONENT_CC_DEFINES+=SHIM_ENABLE_FS_MOUNT
COMPONENT_CC_DEFINES+=SHIM_ENABLE_STORAGE_HELPER_FS_MOUNT
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
endif

#COMPONENT_CC_DEFINES+=ENABLE_AR_AUTO_MODE

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
