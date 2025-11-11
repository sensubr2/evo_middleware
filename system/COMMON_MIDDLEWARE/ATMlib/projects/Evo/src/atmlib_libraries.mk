##############################################################################
#  Copyright (c) 2005  : NDS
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
#  Description  :  Script to compile smp component C sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  BUILD_TYPE                           Type of build
#                                       component name
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_ROOT                             Root of cygwin drive
#  NDS_BUILD_TYPE                       Type of build
#
##############################################################################
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

ATM_LIB := $(COMPONENTS_DIR)/ATM/../

LIBRARIES_MAKEDIR_atmlib_wrapper := ATM/wrapper/src
LIBRARIES_OUTDIR_atmlib_wrapper := ATM/wrapper

LIBRARIES_MAKEDIR_atmlib_mgr := ATM/atmlib_mgr/src
LIBRARIES_OUTDIR_atmlib_mgr := ATM/atmlib_mgr

LIBRARIES_MAKEDIR_carman := ATM/carman/src
LIBRARIES_OUTDIR_carman := ATM/carman

LIBRARIES_MAKEDIR_campman := ATM/campman/src
LIBRARIES_OUTDIR_campman := ATM/campman

LIBRARIES_MAKEDIR_dpe := ATM/dpe/src
LIBRARIES_OUTDIR_dpe := ATM/dpe

LIBRARIES_MAKEDIR_dpg := ATM/dpg/src
LIBRARIES_OUTDIR_dpg := ATM/dpg

LIBRARIES_MAKEDIR_atmlib_mpl_profile_storage := ATM/atmlib_mpl_profile_storage/src
LIBRARIES_OUTDIR_atmlib_mpl_profile_storage := ATM/atmlib_mpl_profile_storage

LIBRARIES_MAKEDIR_atmlib_mpl_profile_message := ATM/atmlib_mpl_profile_message/src
LIBRARIES_OUTDIR_atmlib_mpl_profile_message := ATM/atmlib_mpl_profile_message

LIBRARIES_MAKEDIR_atmlib_mpl_blacklist_message := ATM/atmlib_mpl_blacklist_message/src
LIBRARIES_OUTDIR_atmlib_mpl_blacklist_message := ATM/atmlib_mpl_blacklist_message

LIBRARIES_MAKEDIR_atmlib_mpl_ca_data := ATM/atmlib_mpl_ca_data/src
LIBRARIES_OUTDIR_atmlib_mpl_ca_data := ATM/atmlib_mpl_ca_data

LIBRARIES_MAKEDIR_atmlib_mpl_cat := ATM/atmlib_mpl_cat/src
LIBRARIES_OUTDIR_atmlib_mpl_cat := ATM/atmlib_mpl_cat

LIBRARIES_MAKEDIR_atmlib_mpl_content := ATM/atmlib_mpl_content/src
LIBRARIES_OUTDIR_atmlib_mpl_content := ATM/atmlib_mpl_content

LIBRARIES_MAKEDIR_atmlib_mpl_disk_man := ATM/atmlib_mpl_disk_man/src
LIBRARIES_OUTDIR_atmlib_mpl_disk_man := ATM/atmlib_mpl_disk_man

LIBRARIES_MAKEDIR_atmlib_mpl_report := ATM/atmlib_mpl_report/src
LIBRARIES_OUTDIR_atmlib_mpl_report := ATM/atmlib_mpl_report

LIBRARIES_MAKEDIR_atmlib_mpl_car := ATM/atmlib_mpl_car/src
LIBRARIES_OUTDIR_atmlib_mpl_car := ATM/atmlib_mpl_car


COMPONENT_INCLUDE_PATHS += . ../inc
#fatal error: type.h: No such file or directory
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xpvr/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/BDLMGR/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_casm)

#fatal error: apixdbg.h: No such file or directory
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_cmcf)

#compilation issue in atmlib.c, fatal error: fdm_api_mhc.h: No such file or directory
#Removed fdm dependency and used mhc directly (api_mhc.h) in atmlib_mpl_carousel.h.
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_INCDIR_mhc)

ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_INCDIR_asp)
endif
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/$(LIBRARIES_INCDIR_ars)
#compilation issue in many C files, fatal error: fusionsafec.h: No such file or directory
# Ported fusionsafec.h from Fusion to Evo in below path.
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/ciscosafec/include

#Included for atmlib_mpl_disk_man interface handling
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/notification_services/RNC/inc

##Include DAI-SDK componets
ifeq ($(FEATURE_DAI_SDK),used)
COMPONENT_INCLUDE_PATHS +=$(NDS_ROOT)/../dai-sdk/inc
COMPONENT_INCLUDE_PATHS +=$(NDS_ROOT)/../dai-sdk/src/dai-sdk-port/inc
COMPONENT_INCLUDE_PATHS +=$(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-port/dai-sdk-spl/dai-mem/src/memman/inc
COMPONENT_INCLUDE_PATHS +=$(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-port/dai-sdk-mpl/dai-atm-mpl-port/inc
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-port/dai-sdk-spl/dai-utils/inc
COMPONENT_INCLUDE_PATHS+=$(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-port/dai-sdk-spl/dai-dbengine/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-acm/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-daidb/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-daifs/src/core
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/../dai-sdk/src/dai-sdk-core/dai-sdk-amm/inc
endif

#atmlib/inc
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/inc/

#atmlib/src/inc

ifeq ($(FEATURE_EMS_TEST_FRAME_WORK), used)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/EMS/inc
endif

COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/wrapper/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/atmlib_mgr/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/carman/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/campman/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/dpe/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/dpg/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/atmlib_mpl_content/inc/
COMPONENT_INCLUDE_PATHS += $(ATM_LIB)/src/atmlib_mpl_cat/inc/

###########################
#Multi Process FW Support #
###########################
##MULTI PROCESS is ON for all the IVP platforms
ifeq ($(FEATURE_MULTI_PROC_SYSTEM),used)
COMPONENT_CC_DEFINES+=ENABLE_MULTI_PROCESS_FRAMEWORK
endif

###########################
#DAI SCD Support #
###########################
##FEATURE_DAI_SDK is ON for only SCD based delivery
ifeq ($(FEATURE_DAI_SDK),used)
COMPONENT_CC_DEFINES+=ENABLE_DAI_SCD
endif

#############################################################
####DIAG CHANGES
#############################################################


ifeq ($(strip $(ENABLE_LDAI_LOGS)),on)
ifeq ($(strip $(BUILD_TYPE)),release)
ATM_DEBUG_ENABLE:=yes
ATM_DIAG_DEBUG_LEVEL:= 3
else ifeq ($(strip $(NDS_BUILD_TYPE)),debug)
ATM_DEBUG_ENABLE:=yes
else
ATM_DEBUG_ENABLE:=no
endif
endif

ifeq ($(strip $(ATM_DEBUG_ENABLE)),yes)
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(ATM_DIAG_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
COMPONENT_CC_DEFINES+=DIAG_PMON_OPT_TO_DIAG
endif

#To verify ATM Test code
ifeq ($(strip $(ENABLE_LDAI_TEST_TRIGGERS)),used)
ENABLE_ATM_TEST_TRIGGER := TRUE
COMPONENT_CC_DEFINES+=ENABLE_ATM_TEST_TRIGGER
endif

#######################################
#ENABLE or DISABLE BDL TIME PROBE LOGS#
#######################################
ifeq ($(strip $(ENABLE_BDL_PROBE_LOGS)),on)
COMPONENT_CC_DEFINES+=ENABLE_DIAG_BDL_PROBE
endif

COMPONENT_CC_INHERITABLE_DEFINES += ATM_CONFIG_DEBUG_ON

ATM_USER_API_STUB := not_used

ifeq ($(strip $(FEATURE_ATM_PROFILE_STORAGE_SUPPORT)),unused)
ATM_MPL_PROFILE_STORAGE_STUB := used
else
ATM_MPL_PROFILE_STORAGE_STUB := not_used
endif
ifeq ($(strip $(FEATURE_ATM_PROFILE_MESSAGE_SUPPORT)),unused)
ATM_MPL_PROFILE_MESSAGE_STUB := used
else
ATM_MPL_PROFILE_MESSAGE_STUB := not_used
endif
ATM_MPL_BLACK_LIST_STUB := used
ATM_MPL_CA_DATA_STUB := not_used
ATM_MPL_CAT_STUB := not_used
ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
ATM_MPL_CONTENT_STUB := not_used
else
ATM_MPL_CONTENT_STUB := used
endif
ifeq ($(strip $(BOX_TYPE)),zapper)
ATM_MPL_DISK_MAN_STUB := used
else
ATM_MPL_DISK_MAN_STUB := not_used
endif
ATM_MPL_REPORT_STUB := not_used
ATM_MPL_CAR_STUB := not_used

ifeq ($(findstring ENABLE_DAI_SCD,$(COMPONENT_CC_DEFINES)),ENABLE_DAI_SCD)
ATM_MPL_PROFILE_STORAGE_STUB := used
ATM_MPL_CONTENT_STUB := not_used
ATM_MPL_CAR_STUB := used
endif

COMPONENT_CC_DEFINES += XDEBUG_LAB_COMPILE_LEVEL

DEBUG_LEVEL_atmlib_wrapper := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mgr := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_carman := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_campman := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_dpe := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_dpg := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_profile_storage := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_profile_message := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_blacklist_message := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_ca_data := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_cat := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_content := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_disk_man := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_report := $(NDS_BUILD_TYPE)
DEBUG_LEVEL_atmlib_mpl_car := $(NDS_BUILD_TYPE)

