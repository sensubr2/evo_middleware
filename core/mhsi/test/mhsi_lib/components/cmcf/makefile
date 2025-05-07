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
#  Description  :  Script to build CMCF library component
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:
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
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_ROOT                             Root directory
#
##############################################################################

##########################################################
##		Component include path and build options    	 #
##########################################################

include $(NDS_ROOT)/build.mk

SOURCE_OFFSET:=src/

##############################################
##		Included the cmcf supported feature  #
##############################################

ifeq (used, $(BUILD_TEST_APPLICATION))
include $(CMCF_ROOT_FOLDER)/inc_test.mk
else
include $(CMCF_ROOT_FOLDER)/inc.mk
endif

COMPONENT_NAME:=cmcf

ifeq (used, $(BUILD_TEST_APPLICATION))
CFG_MHSI := mhsi_test.cfg
CFG_MHC := mhc_test.cfg
else
CFG_MHSI := mhsi.cfg
CFG_MHC := mhc.cfg
endif

##########################################################
##		Header files include path					 	 #
##########################################################

COMPONENT_INCLUDE_PATHS:=
COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_INC_OTH)
COMPONENT_INCLUDE_PATHS+=$(PLATFORM_HEADER_ROOT_INC)

COMPONENT_INCLUDE_PATHS+=$(ROOT_INCDIR_API_4_0)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_FOLDER)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_FOLDER)/version
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_INC_FOLDER)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_HDI)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDINT)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDBOOL)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_HDI_CFG)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_FOLDER)/src/common/systemutil/libcomponents/ixml/inc
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_FOLDER)/src/common/systemutil/libcomponents/cjson/inc
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_FOLDER)/src/common/systemutil/libcomponents/md5

ifneq (used, $(BUILD_TEST_APPLICATION))
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_CYG_INFRA)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_CYG_KERNEL)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_PKGCONF)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS)
COMPONENT_INCLUDE_PATHS+=$(COMPONENT_SMIT_INC_OS_SYS)
endif

ifneq (cdi, $(DRIVERS_API))
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_HDI_CFG)
ifeq ($(NDS_HOST),win32)
$(shell ./inc/hdi/config/hexconvert.exe $(CMCF_ROOT_FOLDER)/systemstring.cfg ./inc/hdi/config/systemstring_hdi_config.h g_systemstring_config)
else
$(shell ./inc/hdi/config/hexconvert.lnx $(CMCF_ROOT_FOLDER)/systemstring.cfg ./inc/hdi/config/systemstring_hdi_config.h g_systemstring_config)
endif
ifeq (used, $(FEATURE_MHSI_SUPPORT))
COMPONENT_CC_DEFINES+=ENABLE_MHSI_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(LIBRARIES_INCDIR_cmcf)/hdi/config
ifeq ($(NDS_HOST),win32)
$(shell ./inc/hdi/config/hexconvert.exe $(CMCF_ROOT_FOLDER)/$(CFG_MHSI) ./inc/hdi/config/mhsi.h g_mhsi_config)
else
$(shell ./inc/hdi/config/hexconvert.lnx $(CMCF_ROOT_FOLDER)/$(CFG_MHSI) ./inc/hdi/config/mhsi.h g_mhsi_config)
endif
endif

ifeq (used, $(FEATURE_MHC_SUPPORT))
COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT
COMPONENT_INCLUDE_PATHS+=$(LIBRARIES_INCDIR_cmcf)/hdi/config
ifeq ($(NDS_HOST),win32)
$(shell ./inc/hdi/config/hexconvert.exe $(CMCF_ROOT_FOLDER)/$(CFG_MHC) ./inc/hdi/config/mhc.h g_mhc_config)
else
$(shell ./inc/hdi/config/hexconvert.lnx $(CMCF_ROOT_FOLDER)/$(CFG_MHC) ./inc/hdi/config/mhc.h g_mhc_config)
endif
endif

endif

ifeq ($(CMCF_INC_STDINT), used)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDINT)
endif

ifeq ($(CMCF_INC_STDBOOL), used)
COMPONENT_INCLUDE_PATHS+=$(CMCF_ROOT_STDINT_INC_STDBOOL)
endif

ifeq ($(CMCF_INC_DBENGINE), used)
COMPONENT_INCLUDE_PATHS+=$(COMMON_INCDIR)
endif

ifeq ($(CMCF_INC_SYSTEMUTIL_DLIST), used)
COMPONENT_CC_DEFINES+=CMCF_SYSTEMUITIL_DLIST_USE_MUTEX
endif

##############################################
# Debug Level
##############################################

ifeq (used, $(FEATURE_POSIX_ON_HDI_SUPPORT))
COMPONENT_CC_DEFINES+=SUPPORT_POSIX
endif

COMPONENT_CC_DEFINES+=ENABLE_MHC_SUPPORT
COMPONENT_CC_DEFINES+=ENABLE_MHSI_SUPPORT

COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_ITC_SUPPORT

ifeq ($(CMCF_INC_SYSTEM_STRING),used)
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_STRING_SUPPORT
COMPONENT_CC_DEFINES+=SYSTEMSTRING_UTF8_SUPPORT
endif

COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_ALARM_SUPPORT

ifeq ($(CMCF_INC_SYSTEM_LOCATOR), used)
COMPONENT_CC_DEFINES+=ENABLE_CMCF_SYSTEM_LOCATOR_SUPPORT
endif

ifeq (debug, $(NDS_BUILD_TYPE))
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=$(CMCF_DEBUG_LEVEL)
COMPONENT_CC_DEFINES+=DIAG_ENABLE_ASSERT
COMPONENT_CC_DEFINES+=DEBUG_STRINGS_TO_RS232
COMPONENT_CC_DEFINES+=DEBUG
COMPONENT_CC_DEFINES+=SYSTEMUTIL_MUTEX_DEBUG
COMPONENT_CC_DEFINES+=PRINTF_SUPPORTED
else
COMPONENT_CC_DEFINES+=DIAG_DEBUG_LEVEL=0
endif

DYNAMIC_HEADER_FILE += $(CMCF_ROOT_STDINT_INC_HDI_CFG)/systemstring_hdi_config.h
DYNAMIC_HEADER_FILE += $(CMCF_ROOT_STDINT_INC_HDI_CFG)/mhc.h
DYNAMIC_HEADER_FILE += $(CMCF_ROOT_STDINT_INC_HDI_CFG)/mhsi.h

COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/hdi/systemitc/src/*.o
COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/hdi/systemutil/src/*.o

COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/common/systemconfig/src/*.o
COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/common/systemutil/src/*.o
COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/common/memman/src/*.o
COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/common/systemtime/src/*.o
COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/common/systemalarm/src/*.o
COMPONENT_OBJS_FILE += $(CMCF_ROOT_FOLDER)/src/common/diag/src/*.o

##############################################
##		Included the component source files  #
##############################################

include $(CMCF_ROOT_FOLDER)/src.mk

#########################################################
##		Included make file to build the component objs  #
#########################################################

include $(NDS_ROOT)/mak.mk

###################
# End of makefile #
###################

