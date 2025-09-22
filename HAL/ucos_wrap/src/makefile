#
# Name of the top library
#
# ULive00641537 - Changes to support -finstrument-functions - 1.41 
#CQ=>ULive00780927 - Optimization for OSGetTaskID() to use gettid instead of pthread_getspecific()- v1.44
#CQ=>ULive00795611 - changes in ucos for priority mapping to address ST top 16 priorities v1.46
#CQ=>ULive00795961-Support for SNAPSHOT profiling in ucos wrapper v1.47 
##CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices v1.50
#CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices v1.52
#CQ=>ULive01296506 - Stack profiling and bootup profiling support in ucos v1.54_CI_006
#CQ=>ULive01467235 - Stack Memory Profiling: Modification 1.57_CI_009
#CQ=>ULive01505486- Removal of unused UCOS_WRAP resources for multi process evo stack CI_0020
#CQ=>ULive01724929 - Need to increase the size of task id list to support MAX range of tid value CI_0024
#CQ=>ULive01748936 - OSGetTaskID shall be implemented using UCOS_OPT_USE_PTHREAD_SPECIFIC macro for features requiring task deletion CI_0028, CI_0029
#CQ=>ULive01464476 - Support to set CPU affinity - New API is required (OSThreadSetAffinity) CI_0035
#CQ=>ULive01936656 - Remove the unwanted space while checking the FEATURE_MULTI_PROC_SYSTEM codition in ucos makefile CI_0044
#CQ=>ULive02068610 - Critical Error Logger checkin - CI_0046
#
#LIB_TARGET_NAME = ucos_wrap
#platform:=mipsel-uclinux-gcc
#platform:=win32
COMPONENT_NAME:= ucos_wrap
NDS_BUILD_ROOT:=./Lib

include src.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

#*********************************************************
# Compiler defines for this component
#*********************************************************

ifeq ($(BOX_TYPE),zapper)
ifeq ($(SHIM_MS_STUBS), used)
COMPONENT_CC_DEFINES+=MS_STUBS_INCLUDE
endif
endif

ifeq ($(APP),ffextract)
COMPONENT_CC_DEFINES+=MS_STUBS_INCLUDE
COMPONENT_CC_DEFINES+=NATIVE_APP
endif

ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
COMPONENT_CC_DEFINES+=__inline__=__inline
COMPONENT_CC_DEFINES+=STBS
endif

ifeq ($(ENABLE_LP64_SUPPORT), used)
COMPONENT_CC_DEFINES+=ENABLE_LP64_SUPPORT
endif

##UCOS_CONFIGURATION_DEFINES shall be configured from defines.mk
COMPONENT_CC_DEFINES+=$(UCOS_CONFIGURATION_DEFINES)

COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC

ifeq ($(FEATURE_MR_DVR_SERVER),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_MR_DVR_CLIENT),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_MR_DVR_CLIENT_PH2),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_UPNP_MEDIASERVER),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_UPNP_MEDIARENDERER),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_UPNP_REMOTE_UI_SERVICE),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_MEDIA_EXTENDER),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_IP_ABR_STREAMING),used)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

ifeq ($(FEATURE_SMP_AFFINITY_MODEL),used)
COMPONENT_CC_DEFINES+=SHIM_CPU_TASK_AFFINITY_MODEL
endif


## if UCOS_CONFIG_PTHREAD_SPECIFIC_TASKID is defined then UCOS_OPT_USE_PTHREAD_SPECIFIC is enabled for internal
ifneq ($(findstring UCOS_CONFIG_PTHREAD_SPECIFIC_TASKID, $(COMPONENT_CC_DEFINES)), )
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
endif

COMPONENT_CC_DEFINES+=
COMPONENT_CC_DEFINES+=UCOS_WRAP_BUILD_TARGET="\"$(NDS_BUILD_TYPE)\""
COMPONENT_CC_DEFINES+=UCOS_WRAP_BUILD_TYPE="\"$(NDS_PLATFORM)\""
ifeq ($(FEATURE_DEBUG_STACK_TRACE),used)
COMPONENT_CC_DEFINES+=ENABLE_STACKTRACE
COMPONENT_CC_DEFINES+=DYNAMIC_LINKING
COMPONENT_CC_DEFINES+=COLLECT_STACK_TRACE
##COMPONENT_CC_DEFINES+=STACK_TRACE_WITH_NM
endif
ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
COMPONENT_CC_DEFINES+=UCOS_SG_BUFF_DEBUG
#COMPONENT_CC_DEFINES+=UCOS_WRAP_DEBUG_SUPPORT
ifeq ($(FEATURE_SHIM_2_0),used)
COMPONENT_CC_DEFINES+=SHIM_COMPILE_TIME_DEBUG_SUPPORT
COMPONENT_CC_DEFINES+=SHIM_RUNTIME_DEBUG_SUPPORT
COMPONENT_CC_DEFINES+=SHIM_2_0_DEBUG
endif #ifeq ($(FEATURE_SHIM_2_0),used)
endif #ifeq ($(strip $(NDS_BUILD_TYPE)),debug)

ifeq ($(strip $(NDS_BUILD_TYPE)),release)
COMPONENT_CC_DEFINES+=RELEASE_BUILD_TO_CUSTOMER
endif

ifeq ($(FEATURE_CMCF_UCOS_EXTENSION),used)
COMPONENT_CC_DEFINES+=UCOS_INTERFACE_EXTENSION
endif

ifeq ($(strip $(FEATURE_MULTI_PROC_SYSTEM)), used)
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), BROWSER_PROCESS)
COMPONENT_CC_DEFINES+=UCOS_WRAP_LITE
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), STARTUP_PROCESS)
COMPONENT_CC_DEFINES+=UCOS_WRAP_LITE
endif
endif

ifeq ($(FEATURE_DEBUG_STACK_TRACE),used)
ifeq ($(strip $(FEATURE_MULTI_PROC_SYSTEM)), used)
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), VERIFIER_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"VR_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), BROWSER_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"WK_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), STARTUP_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"ST_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), QT_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"QT_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), dCTAP_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"dCTAP_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), NSCLIENT_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"NSCLIENT_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), CMAF_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"CMAF_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), NSM_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"NSM_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), NS_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"NS_symbols.txt\""
endif
ifeq ($(strip $(EVOLUTION_PROCESS_TYPE)), MW_PROCESS)
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"epg_symbols.txt\""
endif
else
COMPONENT_CC_DEFINES+=SYMBOLS_FILENAME="\"symbols.txt\""	
endif
endif

ifeq (used, $(FEATURE_PERSIST_CRITICAL_ERROR))
COMPONENT_CC_DEFINES+=FEATURE_PERSIST_CRITICAL_ERROR
endif

ifeq ($(VSTB_PROFILE), on)
COMPONENT_CC_DEFINES+=ENABLE_VSTB_PROFILE
endif 

ifeq ($(FEATURE_DEBUG_PTHREAD_CREATOR_INFO),used)
COMPONENT_CC_DEFINES+=UCOS_WRAP_DBG_PTHREAD_CREATOR
COMPONENT_CC_DEFINES+=UCOS_WRAP_DBG_PTHREAD_INFO
endif 

ifeq ($(FEATURE_DEBUG_PTHREAD_INFO),used)
COMPONENT_CC_DEFINES+=UCOS_WRAP_DBG_PTHREAD_INFO
endif  

#*********************************************************
# List of libraries required by this component:
# Note - swap "src" for "mock" to build the stubbed
# version of a particular component
#*********************************************************

#COMPONENT_SOURCE_LIBRARIES:=sim_toolbox_src 

#*********************************************************
# Include paths for this component
#*********************************************************

COMPONENT_INCLUDE_PATHS:= ../inc 
ifeq ($(FEATURE_SHIM_2_0), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_HDI_CDI_SHIM_2_0)
else
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi2cdi_shim)
endif
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtv)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cdi/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_xtvser)
COMPONENT_INCLUDE_PATHS+=../../tools/compilers/toolchain-7401/mipsel-linux-uclibc/include
COMPONENT_INCLUDE_PATHS+=../../../tools/compilers/toolchain-7401/mipsel-linux-uclib/include
COMPONENT_INCLUDE_PATHS+=../tools/compilers/toolchain-7401/mipsel-linux-uclibc/include
COMPONENT_INCLUDE_PATHS+=../../tools/cots/cygwin_win32/usr/include
ifneq ($(findstring ST, $(NDS_CHIPSET)), )
COMPONENT_INCLUDE_PATHS+=COMPONENT_INCLUDE_PATHS:= ../inc/porting/ST
else
COMPONENT_INCLUDE_PATHS+=COMPONENT_INCLUDE_PATHS:= ../inc/porting/BRCM
endif

ifeq (used, $(FEATURE_PERSIST_CRITICAL_ERROR))
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_ErrorLogger)
endif

ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),QT_PROCESS CMAF_PROCESS),)
COMPONENT_CPP_OPTIONS_ADD += -fPIC
COMPONENT_CC_OPTIONS_ADD += -fPIC
endif

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)


#include ./make.rules.$(platform)



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
