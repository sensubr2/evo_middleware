#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  Makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile VM library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision: 1.1 $$Author: mazahira $$Date: 2009/10/09 10:04:17 $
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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#This is to get the feature specific macros from customer specific folder
#-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vm_mchai)
SOURCE_OFFSET:=code/

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := vm_mchai

ifeq ($(PROJECT_PARENT),fusion2)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
endif


#***********************************************************
# compile mchai for CI
#***********************************************************

export JAVA_NDS_ROOT:=$(NDS_ROOT)
export MCHAI_VM:=$(LIBRARIES_SRCDIR_vm_mchai)

ifeq ($(NDS_HOST),linux)
    LOCAL_FDCON:=..\..\EpgEngine\Java\bin\fdcon12.lnx
else
    LOCAL_FDCON:=..\..\EpgEngine\Java\bin\fdcon12.exe
endif

export FDCON:=$(LOCAL_FDCON)

ifeq ($(FEATURE_ALL), on)
    export JAVA_FEATURE_ALL:=on

    COMPONENT_CC_DEFINES+= FEATURE_MCHAI_DEBUGGER
    export MCHAI_DEBUGGER:=MCHAI_DEBUGGER_ENABLED
else
    export JAVA_FEATURE_ALL:=off
    export MCHAI_DEBUGGER:=MCHAI_DEBUGGER_DISABLED
endif

ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
export JAVA_ENDIANNESS:=BIG_ENDIAN
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
export JAVA_ENDIANNESS:=LITTLE_ENDIAN
endif

all::
ifeq ($(FEATURE_MCHAI_CI_COMPILATION), on)
	echo "java compilation start"
	echo ANT_HOME = $(ANT_HOME)
	echo JAVA_HOME = $(JAVA_HOME)
	${ANT_HOME}/bin/ant --noconfig -buildfile ./buildmchai.xml
	echo "java compilation done"
endif

#*********************************************************
# Compiler defines for this component
#*********************************************************

COMPONENT_CC_DEFINES:=

# Defines for EPGEngine Java Feature Diversity.
#*********************************************************

# HD_GRAPHICS Support Releated
#*************************************************
ifeq ($(strip $(FEATURE_HD_OSD)), used)
COMPONENT_CC_DEFINES+=HD_GRAPHICS
endif

ifeq (used, $(strip $(FEATURE_ENABLE_EPG_RELOAD)))
COMPONENT_CC_DEFINES+= FEATURE_ENABLE_EPG_RELOAD
ENGINE_JAVA_FEATURES+=FEATURE_ENABLE_EPG_RELOAD:=used
endif

ifeq ($(PROJECT_PARENT),fusion2)
COMPONENT_CC_DEFINES+=VMENGINE_BUILD_TYPE="\"$(NDS_BUILD_TYPE_vm_mchai)\""
else
COMPONENT_CC_DEFINES+=VMENGINE_BUILD_TYPE="\"$(NDS_BUILD_TYPE)\""
endif

COMPONENT_CC_DEFINES+=VMENGINE_BUILD_TARGET="\"$(NDS_PLATFORM)\""
COMPONENT_CC_DEFINES+=$(CUSTOMER)
COMPONENT_CC_DEFINES+=$(ENGINE_CONFIGURATION_DEFINES)
COMPONENT_CC_DEFINES+=COMP_ID="g_epge_comp_id"

ifeq ($(CMAF_LOGS_ENABLE), ON)
COMPONENT_CC_DEFINES+=ENABLE_CMAF_LOGS
endif

ifeq (used, $(FEATURE_CMAF_2_0))
COMPONENT_CC_DEFINES+= FEATURE_CMAF_2_0
ifeq (used, $(strip $(FEATURE_JVM_FOR_CMAF)))
COMPONENT_CC_DEFINES+= FEATURE_JVM_FOR_CMAF
endif
endif

#droid defines
ifeq ($(APP), droid)
COMPONENT_CC_DEFINES+=DROID_DEBUG
endif

######## ENG_IEX_LOGS : START
ifeq ($(DEBUG_LOG_IEX_LOGGER), used)
COMPONENT_CC_DEFINES+=ENG_IEX_LOGS
COMPONENT_CC_DEFINES+=EPG_IEX_LOGS
endif
########### ENG_IEX_LOGS : END

# Defines Generic to platform for this component
#*********************************************************
COMPONENT_CC_DEFINES+=USE_CLASS_HASHTABLE
#For bootup performance measurement
#********************************************************
ifeq ($(DEBUG_LEVEL_channel_change_analysis), level1)
COMPONENT_CC_DEFINES+=BOOT_UP_PERFORMANCE_LEVEL1
endif

# Define Specific to platform for this component
#*********************************************************
ifeq ($(strip $(PLATFORM_API)), 40)
COMPONENT_CC_DEFINES+=API=40
endif
# Defines Generic to all platform (Like Appengine makefile)
#*********************************************************
COMPONENT_CC_DEFINES+= MW_CORE
ifeq ($(strip $(PLATFORM_HDI)), 40)
COMPONENT_CC_DEFINES+=HDI=40
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_BIG_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif
ifeq ($(strip $(PLATFORM_CPU)), CPU_LITTLE_ENDIAN)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

#*********************************************************
#In HDI builds, DEBUG_JEPG=IEX should be used along with DEBUG_LOG_IEX_LOGGER,
#in order to enable the RS232 ports across which the ENG and EPG logs will
#get printed
#*********************************************************
ifeq ($(DEBUG_JEPG),IEX)
override PROJECT_DEFINES+=F2_IEX_DEBUG
endif
ifeq ($(PROJECT_PARENT),fusion2)

ifeq ($(NDS_BUILD_TYPE_vm_mchai), debug)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
COMPONENT_CC_DEFINES+=NAME_TREES
endif

else

ifeq ($(DRIVERS_API), cdi)
COMPONENT_CC_DEFINES+=CDI_IMPLEMENTATION
endif

ifeq ($(NDS_BUILD_TYPE), debug)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
COMPONENT_CC_DEFINES+=NAME_TREES
COMPONENT_CC_DEFINES+=ENG_MCHAI_DBG
endif
endif

ifeq ($(ENABLE_STACK_TRACE), used)
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=_DEBUG
COMPONENT_CC_DEFINES+=NAME_TREES
endif

ifeq (used, $(strip $(ENABLE_GENIE_PRINT)))
COMPONENT_CC_DEFINES+=ENABLE_GENIE_PRINT
endif

#The FEATURE_ALL is used only for the CI.This is not specfic to any project

ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+=FEATURE_ALL

ifeq ($(PLATFORM_BOX), dncu)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif

ifeq ($(PLATFORM_BOX), BCM7401)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), BCM7402)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUAC01ZC)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUA02ZC)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUAC04MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUA05MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUA06MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), HUBD01MS)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), KAZ03ZC)
COMPONENT_CC_DEFINES+=CPU_LITTLE_ENDIAN
endif

ifeq ($(PLATFORM_BOX), KAE01ZC)
COMPONENT_CC_DEFINES+=CPU_BIG_ENDIAN
endif

endif

##### Feature Specific Defines for this component #######
#*********************************************************

# CUSTOM_JAVA_HEAP_SIZE_KBYTES Releated
#*************************************************

ifdef PLATFORM_CUSTOM_JAVA_HEAP_SIZE_KBYTES
COMPONENT_CC_DEFINES+=CUSTOM_JAVA_HEAP_SIZE_KBYTES=$(strip $(PLATFORM_CUSTOM_JAVA_HEAP_SIZE_KBYTES))
endif

###START of Feature DCL
ifdef FEATURE_DYNAMIC_CLASS_LOADING
#Maximum allowed number of fdr loading through DCL
ifdef PLATFORM_MAX_NUM_ALLOWED_DYN_FDRS
COMPONENT_CC_DEFINES+=MAX_NUM_ALLOWED_DYN_FDRS=$(strip $(PLATFORM_MAX_NUM_ALLOWED_DYN_FDRS))
endif

#Maximum allowed number of fdr loading through DCL
ifdef PLATFORM_MAX_NUM_CLASSES_IN_DYN_FDR
COMPONENT_CC_DEFINES+=MAX_NUM_CLASSES_IN_DYN_FDR=$(strip $(PLATFORM_MAX_NUM_CLASSES_IN_DYN_FDR))
endif
else
ifeq ($(FEATURE_ALL), off)
COMPONENT_CC_DEFINES+=MAX_NUM_ALLOWED_DYN_FDRS=0
COMPONENT_CC_DEFINES+=MAX_NUM_CLASSES_IN_DYN_FDR=0
endif
endif
###End of Feature DCL

# java debugging for EPG
ifeq (used, $(strip $(FEATURE_MCHAI_DEBUGGER)))
COMPONENT_CC_DEFINES+= FEATURE_MCHAI_DEBUGGER
ifdef PLATFORM_TCP_PORT_CONFIGURATION
COMPONENT_CC_DEFINES+=TCP_PORT_CONFIGURATION=$(strip $(PLATFORM_TCP_PORT_CONFIGURATION))
endif

endif


# FEATURE_ALL started
ifeq ($(FEATURE_ALL), on)

COMPONENT_CC_DEFINES+= FEATURE_ANIMAGIK
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
COMPONENT_CC_DEFINES+= FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
COMPONENT_CC_DEFINES+= FEATURE_VM_NATIVE_PROFILING
COMPONENT_CC_DEFINES+= FEATURE_CABLE_VOD
COMPONENT_CC_DEFINES+= FEATURE_IP_VOD
COMPONENT_CC_DEFINES+= FEATURE_RCU_LOW_BATTERY
COMPONENT_CC_DEFINES+= FEATURE_DYNAMIC_CLASS_LOADING
COMPONENT_CC_DEFINES+= FEATURE_ANIMAGIK
COMPONENT_CC_DEFINES+= FEATURE_JAVA_REFLECTION
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE
COMPONENT_CC_DEFINES+= FEATURE_FFS
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_EXTENDER
COMPONENT_CC_DEFINES+= FEATURE_IP_HTTP_TS_PLAYBACK
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
COMPONENT_CC_DEFINES+= FEATURE_IXTV
COMPONENT_CC_DEFINES+=FEATURE_KARAOKE
COMPONENT_CC_DEFINES+= FEATURE_VOICE_RECOGNITION
# Else of Feature All
else

ifeq ($(strip $(FEATURE_KARAOKE)), used)
COMPONENT_CC_DEFINES+=FEATURE_KARAOKE
COMPONENT_CC_DEFINES+=FEATURE_PLUGGABLE_DEVICE
ENGINE_JAVA_FEATURES+=FEATURE_PLUGGABLE_DEVICE:=used
endif

ifeq ($(FEATURE_PASSIVE_STANDBY), used)
COMPONENT_CC_DEFINES+= FEATURE_PASSIVE_STANDBY
endif

ifeq (used, $(strip $(FEATURE_IXTV)))
COMPONENT_CC_DEFINES+= FEATURE_IXTV
endif

ifeq (used, $(strip $(FEATURE_GIRGIT_MANAGER)))
COMPONENT_CC_DEFINES+= FEATURE_GIRGIT_MANAGER
endif

ifeq (used, $(strip $(FEATURE_GiM_COMPRESSSION_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_GiM_COMPRESSSION_SUPPORT
endif

# FEATURE_IP_SUPPORT  Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_IP_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_IP_SUPPORT
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif

ifeq (used, $(strip $(FEATURE_PSTN_CALLBACK)))
COMPONENT_CC_DEFINES+= FEATURE_PSTN_CALLBACK
COMPONENT_CC_DEFINES+= RETURN_PATH_SUPPORTED
endif


# FEATURE_CABLE_VOD Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_CABLE_VOD)))
COMPONENT_CC_DEFINES+= FEATURE_CABLE_VOD
endif

# FEATURE_IP_VOD Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_IP_VOD)))
COMPONENT_CC_DEFINES+= FEATURE_IP_VOD
endif

# FEATURE_IP_MS_VOD Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_IP_MS_VOD)))
COMPONENT_CC_DEFINES+= FEATURE_IP_VOD
endif

# FEATURE_JAVA_REFLECTION Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_JAVA_REFLECTION)))
COMPONENT_CC_DEFINES+= FEATURE_JAVA_REFLECTION
endif

ifeq (used, $(strip $(FEATURE_APPLICATION_SIGNING)))
COMPONENT_CC_DEFINES+= FEATURE_APPLICATION_SIGNING
endif


ifeq (used, $(strip $(FEATURE_EPG_FREEZE_ON_ITV_TRANSITION)))
COMPONENT_CC_DEFINES+= FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
 ifeq (used, $(strip $(FEATURE_FREEZED_JAVA_HEAP_COMPRESSION)))
 COMPONENT_CC_DEFINES+= FEATURE_FREEZED_JAVA_HEAP_COMPRESSION
 endif
endif


ifeq (used, $(strip $(FEATURE_OVERLAY_APP)))
COMPONENT_CC_DEFINES+= FEATURE_OVERLAY_APP
endif


ifeq (used, $(strip $(FEATURE_VM_NATIVE_PROFILING)))
COMPONENT_CC_DEFINES+= FEATURE_VM_NATIVE_PROFILING
endif


ifeq (used, $(strip $(FEATURE_RCU_LOW_BATTERY)))
COMPONENT_CC_DEFINES+= FEATURE_RCU_LOW_BATTERY
endif


ifeq (used, $(strip $(FEATURE_DYNAMIC_CLASS_LOADING)))
COMPONENT_CC_DEFINES+= FEATURE_DYNAMIC_CLASS_LOADING
endif

ifeq (used, $(strip $(FEATURE_GAMESENGINE)))
COMPONENT_CC_DEFINES+= FEATURE_GAMESENGINE
endif

# Animation Engine Releated
#*************************************************
ifeq ($(strip $(FEATURE_ANIMAGIK)), used)
COMPONENT_CC_DEFINES+=FEATURE_ANIMAGIK
endif

ifeq ($(FEATURE_APPSTORE), used)
COMPONENT_CC_DEFINES+= FEATURE_APPSTORE
endif

ifeq ($(FILE_SYSTEM), FFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
ENGINE_JAVA_FEATURES+=FEATURE_FFS:=used
endif

ifeq ($(FILE_SYSTEM), JFFS)
COMPONENT_CC_DEFINES+= FEATURE_FFS
ENGINE_JAVA_FEATURES+=FEATURE_FFS:=used
endif

ifeq (used, $(strip $(FEATURE_MEDIA_EXTENDER)))
COMPONENT_CC_DEFINES+= FEATURE_MEDIA_EXTENDER
COMPONENT_CC_DEFINES+= FEATURE_IP_HTTP_TS_PLAYBACK
endif
ifeq ($(FEATURE_USB_XTVLITE), used)
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
ENGINE_JAVA_FEATURES+=FEATURE_PLUGGABLE_DEVICE:=used
COMPONENT_CC_DEFINES+= EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
endif

ifeq ($(FEATURE_HDD_EXTENDER_SUPPORT), used)
COMPONENT_CC_DEFINES+= EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
endif

ifeq ($(FEATURE_USB_ETHERNET_DONGLE), used)
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
ENGINE_JAVA_FEATURES+=FEATURE_PLUGGABLE_DEVICE:=used
endif

ifeq ($(FEATURE_JUNGO_USB), used)
COMPONENT_CC_DEFINES+= FEATURE_PLUGGABLE_DEVICE
ENGINE_JAVA_FEATURES+=FEATURE_PLUGGABLE_DEVICE:=used
endif

# FEATURE_VOICE_RECOGNITION Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_VOICE_RECOGNITION)))
COMPONENT_CC_DEFINES+= FEATURE_VOICE_RECOGNITION
endif

ifeq (used, $(strip $(FEATURE_REMOTE_QUICKSET)))
COMPONENT_CC_DEFINES+= FEATURE_REMOTE_QUICKSET
endif

# FEATURE_OSD_FADE_OUT_SUPPORTED  Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_OSD_FADE_OUT_SUPPORTED)))
COMPONENT_CC_DEFINES+= FEATURE_OSD_FADE_OUT_SUPPORTED
endif

# FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#*************************************************
ifeq (used, $(strip $(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION)))
COMPONENT_CC_DEFINES+= FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
endif

endif

ifneq ($(strip $(FEATURE_BDOM)), unused)
COMPONENT_CC_DEFINES+=FEATURE_BDOM
endif

ifneq ($(strip $(FEATURE_IVG)), unused)
COMPONENT_CC_DEFINES+=FEATURE_IVG
endif


ifeq ($(strip $(FEATURE_MCHAI_64K_CLASSES_SUPPORTED)), used)
COMPONENT_CC_DEFINES+=MCHAI_64K_CLASSES_SUPPORTED
endif
#MULTIPROCESS FEATURE Support Related
#**************************************************
ifeq (used, $(strip $(FEATURE_MULTI_PROC_SYSTEM)))
COMPONENT_CC_DEFINES+= FEATURE_MULTI_PROC_SYSTEM
COMPONENT_CC_DEFINES+= ENABLE_MULTI_PROCESS_FRAMEWORK
endif


ifeq (used, $(FEATURE_PERSIST_CRITICAL_ERROR))
COMPONENT_CC_DEFINES+=FEATURE_PERSIST_CRITICAL_ERROR
endif


ifeq (used, $(strip $(FEATURE_SERVERSOCKET_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_SERVERSOCKET_SUPPORT
ENGINE_JAVA_FEATURES+=FEATURE_SERVERSOCKET_SUPPORT:=used
endif

# FEATURE_GENERIC_QR_CODE_SUPPORT Support Releated
#*************************************************
ifeq (used, $(strip $(FEATURE_GENERIC_QR_CODE_SUPPORT)))
COMPONENT_CC_DEFINES+= FEATURE_GENERIC_QR_CODE_SUPPORT
endif

# 64 bit flag to enable
ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

ifeq ($(FEATURE_COVERT_FP_EX), used)
COMPONENT_CC_DEFINES+=COVERT_FP_EX
endif

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS+= $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_graphics)/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_interactiveheaders)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_VM_CMN)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_VM_MCHAI)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)/com/nds
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ucos_wrap)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/msp/msp_core/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_appengine)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)

ifeq (used, $(FEATURE_GIRGIT_MANAGER))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_girgitmanager)
endif
ifeq (used, $(FEATURE_PERSIST_CRITICAL_ERROR))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ErrorLogger)
endif

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/FusionOSExt/inc
endif

ifeq (used, $(strip $(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_girgit_ae)/GIRGIT_RE/src/epg_adaptor/gre_aem/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_girgit_ae)/GIRGIT_RE/src/epg_adaptor/gre_system/inc
endif
ifeq ($(APP), droid)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_iengine)
endif

ifeq ($(strip $(FEATURE_VGC_SUPPORT_FOR_FUSION)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
endif
ifeq ($(strip $(FEATURE_EPG_FREEZE_ON_ITV_TRANSITION)), used)
ifeq ($(strip $(FEATURE_FREEZED_JAVA_HEAP_COMPRESSION)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)/zlib
endif
endif

ifeq ($(strip $(FEATURE_GIRGIT_MANAGER)), used)
ifeq ($(strip $(FEATURE_GiM_COMPRESSSION_SUPPORT)), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)/zlib
endif
endif

ifeq (used, $(strip $(FEATURE_MCHAI_DEBUGGER)))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_epgengine)/dc_utils/mchaivm
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################

