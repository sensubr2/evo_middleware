#
# Name of the top library
#
# ULive00641537 - Changes to support -finstrument-functions - 1.41 
#CQ=>ULive00780927 - Optimization for OSGetTaskID() to use gettid instead of pthread_getspecific()- v1.44
#CQ=>ULive00795611 - changes in ucos for priority mapping to address ST top 16 priorities v1.46
#CQ=>ULive00795961-Support for SNAPSHOT profiling in ucos wrapper v1.47 
##CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices v1.50
#CQ=>ULive01110941 - Extension of ucos wrap API's to support the requirements of Companion devices v1.52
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

ifeq ($(NDS_PLATFORM),NDS_INTEL_X86_WIN_STBS_02)
COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC
COMPONENT_CC_DEFINES+=__inline__=__inline
COMPONENT_CC_DEFINES+=STBS
endif

# To Be ADDED - Previous configuration will be supported if this flag is enabled
#COMPONENT_CC_DEFINES+=UCOS_OPT_USE_PTHREAD_SPECIFIC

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
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/xtv/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/hdi4/INC
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/cdi/include
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/xtv/xtvser/inc
COMPONENT_INCLUDE_PATHS+=../../tools/compilers/toolchain-7401/mipsel-linux-uclibc/include
COMPONENT_INCLUDE_PATHS+=../../../tools/compilers/toolchain-7401/mipsel-linux-uclib/include
COMPONENT_INCLUDE_PATHS+=../tools/compilers/toolchain-7401/mipsel-linux-uclibc/include
COMPONENT_INCLUDE_PATHS+=../tools/compilers/toolchain-7401/mipsel-linux-uclibc/include
COMPONENT_INCLUDE_PATHS+=../../tools/cots/cygwin_win32/usr/include
ifneq ($(findstring ST, $(NDS_CHIPSET)), )
COMPONENT_INCLUDE_PATHS+=COMPONENT_INCLUDE_PATHS:= ../inc/porting/ST
else
COMPONENT_INCLUDE_PATHS+=COMPONENT_INCLUDE_PATHS:= ../inc/porting/BRCM
endif


#include ./make.rules.$(platform)



#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################
