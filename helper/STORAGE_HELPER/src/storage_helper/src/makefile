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
#  Description  :  Script to compile information_services STORAGE_HELPER library component C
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
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=storage_helper_api

ifeq (exists, $(shell [ -f $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk ] && echo exists))
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
else
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
endif

#note:
#src.mk should be added after adding platform dependent defines.
#Line which includes src.mk is moved down.
#src.mk is dependent on STORAGE_USE_LNX_NON_DARWIN_NVRAM_SB macro
#which is defined according to the platform. So, line which includes src.mk is 
#added last.
#

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES :=

# Ensure PLATFORMS_TOOLS_ROOT exists (set to VOB_ROOT if it does not already exist)
ifeq (,$(PLATFORMS_TOOLS_ROOT))
  LOCAL_MSG := PLATFORMS_TOOLS_ROOT does not exist, so setting VOB_ROOT as PLATFORMS_TOOLS_ROOT path!
  $(call WARNING,LOCAL_MSG) 
  PLATFORMS_TOOLS_ROOT:=$(VOB_ROOT)
endif

#Currently our helper makefile is supporting Linux and Windows OS only.
#Revisit this place for other Operating systems.
ifeq "$(findstring NDS_INTEL_X86_WIN_STBS_,$(NDS_PLATFORM))" "NDS_INTEL_X86_WIN_STBS_"
	ifeq ($(NDS_HOST), linux)
		COMPONENT_CC_DEFINES += _STORAGE_CROSSNT
	else
		COMPONENT_CC_DEFINES += _STORAGE_WIN32
	endif
else

	ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_NATIVE)	
		COMPONENT_CC_DEFINES+= _STORAGE_LINUX
		COMPONENT_CC_DEFINES+= _STORAGE_LINUX_INTEL_NATIVE	
		COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_I386		

	else
		ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_LNUX_FLIP_01)
			COMPONENT_CC_DEFINES+= _STORAGE_LINUX	
			COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_I386
			COMPONENT_CC_DEFINES += _STORAGE_LINUX_STB  
		
		else
			ifeq "$(findstring _LNUX,$(NDS_PLATFORM))" "_LNUX"
				COMPONENT_CC_DEFINES += _STORAGE_LINUX			
				COMPONENT_CC_DEFINES += _STORAGE_LINUX_STB			
			else
				ifeq "$(findstring _LINUX,$(NDS_PLATFORM))" "_LINUX"
					COMPONENT_CC_DEFINES += _STORAGE_LINUX
					COMPONENT_CC_DEFINES += _STORAGE_LINUX_STB
				else
					#The below platform is an exception.It is a type-o created by the CC admin team on platform creation.
					# They reckon it is difficult to change it. So we treat this platform name as an exception.
					ifeq ($(NDS_PLATFORM), REF_BCM97231_BCM7231_LNX_01)
						COMPONENT_CC_DEFINES += _STORAGE_LINUX
						COMPONENT_CC_DEFINES += _STORAGE_LINUX_STB
					else
						$(error "New Platform - Unable to identify the Operating System")
					endif
				endif
			endif
		endif
	endif
endif

#Specify the Architecture
ifeq (mips, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_MIPS
endif
ifeq (arm, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_ARM
endif
ifeq (i386, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_I386
endif
ifeq (i686-cm, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_X86
endif
ifeq (sh, $(ARCH))
	COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_SH
endif

#Currently our helper makefile is supporting Linux and Windows OS only.
#64-bit integer management is supported on both these operation systems.
#That's why this macros is enabled by default. FOr other OS, revisit this place.
COMPONENT_CC_DEFINES += _HAVE_LONG_LONG

HELPER_CONFIG_PATH +=

ifeq ($(MIDDLEWARE), core)
HELPER_CONFIG_PATH+=$(NDS_ROOT)/projects/$(CUSTOMER)/$(TARGET)/helpers_config.mk
else
HELPER_CONFIG_PATH+=$(PLATFORMS_TOOLS_ROOT)/$(NDS_FUSIONOS)/BLD_$(NDS_PLATFORM)/platform_cfg/$(NDS_HOST)/helpers_config.mk
endif

ifneq (,$(wildcard $(HELPER_CONFIG_PATH)))
  $(warning "$(HELPER_CONFIG_PATH) exists")
  include $(HELPER_CONFIG_PATH)

  COMPONENT_CC_DEFINES+=$(HELPER_CUSTOMIZATION_DEFINES)
  COMPONENT_CC_DEFINES+=_USE_HELPERS_CONFIG   
else
  $(warning "$(HELPER_CONFIG_PATH) not exists")
  include legacy_platform_config.mk
  COMPONENT_CC_DEFINES+=_USE_LEGACY_PLATFORM_CONFIG  
endif

ifeq ($(MIDDLEWARE), core)
COMPONENT_CC_DEFINES += _STORAGE_CLONE_EXEC
endif

$(warning "*************************************************************************")
$(warning  "List of defines exported by the HELPER_CUSTOMIZATION_DEFINES: ")
$(warning  "*************************************************************************")
$(warning  "HELPER_CUSTOMIZATION_DEFINES = $(HELPER_CUSTOMIZATION_DEFINES)")

#src.mk should be added here only. Don't move src.mk from here.
#src.mk is dependent on STORAGE_USE_LNX_NON_DARWIN_NVRAM_SB macro
#which is defined according to the platform.
#
include src.mk

#Debug support
ifeq ($(NDS_BUILD_TYPE_$(COMPONENT_NAME)), debug)
    COMPONENT_CC_DEFINES += _STORAGE_HELPER_DEBUG      # to activate traces
endif

#For evolution projects
ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
    COMPONENT_CC_DEFINES += _STORAGE_HELPER_DEBUG      # to activate traces
endif

ifeq ($(STORAGE_OPTION), mem_help)
    COMPONENT_CC_DEFINES += _STORAGE_MEM_HELP
endif

ifeq ($(FEATURE_PROCESS_PRIVILEGE),used)
COMPONENT_CC_DEFINES+=ENABLE_PROCESS_PRIVILEGE
endif

#For IVP projects
ifeq ($(FEATURE_INFINITE_UX_SUPPORT),used)
COMPONENT_CC_DEFINES+=ENABLE_INFINITE_UX_SUPPORT
endif

#src.mk should be included prior to this line
COMPONENT_CC_DEFINES += _STORAGE_PLATFORM=\"$(NDS_PLATFORM)\"
COMPONENT_CC_DEFINES += _STORAGE_PLATFORM_ARCH=\"$(filter _STORAGE_PLATFORM_%,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_OS=\"$(filter _STORAGE_LINUX _STORAGE_CROSSNT _STORAGE_WIN32,$(COMPONENT_CC_DEFINES))\"
COMPONENT_CC_DEFINES += _STORAGE_NVRAM_FILE=\"$(filter %_sb.c,$(COMPONENT_C_FILES))\"
#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= \
	$(STORAGE_CDI_INC)										\
	../../../inc	\
	../../../src/inc

ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
    COMPONENT_INCLUDE_PATHS+=$(PLATFORMS_TOOLS_ROOT)/FUSIONOS_INPUT_DEL/DEL_PHI_STM_ST20_OS20_GNS_01/adapt_layer/s9cdi/CDIDrivers/comp/CDII_Common
endif

ifeq ($(NDS_PLATFORM), SAM_STM_ST20_OS20_GNS_01)
    COMPONENT_INCLUDE_PATHS+=$(PLATFORMS_TOOLS_ROOT)/FUSIONOS_INPUT_DEL/DEL_SAM_STM_ST20_OS20_GNS_01/adapt_layer/s9cdi/CDIDrivers/comp/CDII_Common
endif

#MSCQ1724724: Enhance the Storage Helper makefile to add the CDI_INC  include path for Evo projects
ifeq ($(MIDDLEWARE), core)	
	COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_CDI)
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################



