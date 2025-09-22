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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile xdebug component C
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
#  COMPONENT_CC_DEFINES_DEBUG           Common debug flags for this componen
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
COMPONENTS_DIR := ../..

prologue: all cp_libs
TARGET_DIR:=$(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/libs/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
TARGET_LIB_DIR:=$(TARGET_DIR)/Libs_$(HARM_TYPE)
.PHONY: cp_libs
cp_libs:
	@echo "Copying Harmonizer $(HARM_TYPE) libraries to $(NDS_PLATFORM) folder"
	$(COMMANDS_MKDIR) $(TARGET_DIR)
	$(COMMANDS_MKDIR) $(TARGET_LIB_DIR)
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/harmonizer/$(HARM_TYPE)/final/$(COMPONENT_NAME)$(PLATFORM_LIB_SUFFIX)" $(TARGET_DIR)/$(COMPONENT_NAME)_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)
#****************************************************************
# Copy all the sub-libs from artifacts to the Harm/.../libs/target_name
#****************************************************************
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/xtvfs/xtvfs$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/xtvfs_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/xdat/xdat$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/xdat_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/xdebug$(DT)/xdebug$(DT)$(PLATFORM_LIB_SUFFIX)"  $(TARGET_LIB_DIR)/xdebug$(DT)_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/xosglue/xosglue$(PLATFORM_LIB_SUFFIX)"  $(TARGET_LIB_DIR)/xosglue_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/harmonizer/$(HARM_TYPE)/xtvharm_g4_$(HARM_TYPE)$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/xtvharm_g4_$(HARM_TYPE)_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
#****************************************************************
# Copy the sub-libs that are special for each of the targets (fs, rasp, ...)
#****************************************************************
ifeq ($(HARM_TYPE), fs)		
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/porting/porting$(PLATFORM_LIB_SUFFIX)" "$(TARGET_LIB_DIR)/porting_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)"
endif

ifeq ($(HARM_TYPE), rasp)		
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/porting/porting$(PLATFORM_LIB_SUFFIX)" "$(TARGET_LIB_DIR)/porting_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)"
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/rhl/rhl$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/rhl_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/DataMgr/HFL_DataMgr$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/HFL_DataMgr_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/DataMgrScriptLoader/HFL_DataMgrScriptLoader$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/HFL_DataMgrScriptLoader_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
endif
	
ifeq ($(HARM_TYPE), prclr)		
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/porting/porting$(PLATFORM_LIB_SUFFIX)" "$(TARGET_LIB_DIR)/porting_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)"
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/rhl/rhl$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/rhl_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/mdi/mdi$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/mdi_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/DataMgr/HFL_DataMgr$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/HFL_DataMgr_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/DataMgrScriptLoader/HFL_DataMgrScriptLoader$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/HFL_DataMgrScriptLoader_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	-$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/mediastreamer/mediastreamer$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/mediastreamer_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	-$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/flm/flm$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/flm_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
endif

ifeq ($(HARM_TYPE), prscr)		
ifeq ($(PDL), on)		
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/mediastreamer/mediastreamer$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/mediastreamer_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/flm/flm$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/flm_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/impexp/impexp$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/impexp_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)			
endif
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/rhl/rhl$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/rhl_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/mdi/mdi$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/mdi_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(COMPONENTS_DIR)/$(XTV_PATH)/verifier/$(NDS_PLATFORM)/verifier_harm_g4$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/verifier_harm_g4$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/DataMgr/HFL_DataMgr$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/HFL_DataMgr_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/DataMgrScriptLoader/HFL_DataMgrScriptLoader$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/HFL_DataMgrScriptLoader_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	-$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/xtvser/mediastreamer/mediastreamer$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/mediastreamer_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	
	-$(COMMANDS_CP) "$(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/flm/flm$(PLATFORM_LIB_SUFFIX)" $(TARGET_LIB_DIR)/flm_$(NDS_BUILD_TYPE)$(PLATFORM_LIB_SUFFIX)	

endif
#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := harmonizer_$(HARM_TYPE)

#*********************************************************
# Compiler defines for this component
#*********************************************************
ifeq ($(HARM_TYPE), fs)		
    
#*********************************************************
# List of libraries required by this component:
#*********************************************************
COMPONENT_SOURCE_LIBRARIES+=xtvharm_g4_$(HARM_TYPE)
COMPONENT_SOURCE_LIBRARIES+=xtvfs
COMPONENT_SOURCE_LIBRARIES+=porting
COMPONENT_SOURCE_LIBRARIES+=xosglue
COMPONENT_SOURCE_LIBRARIES+=xdebug$(DT)
COMPONENT_SOURCE_LIBRARIES+=xdat
endif

################################################
# Rasp harmonizer
################################################
ifeq ($(HARM_TYPE), rasp)
COMPONENT_SOURCE_LIBRARIES+=xtvharm_g4_$(HARM_TYPE)
COMPONENT_SOURCE_LIBRARIES+=porting
COMPONENT_SOURCE_LIBRARIES+=xosglue
COMPONENT_SOURCE_LIBRARIES+=xtvfs
COMPONENT_SOURCE_LIBRARIES+=rhl
COMPONENT_SOURCE_LIBRARIES+=xdebug$(DT)
COMPONENT_SOURCE_LIBRARIES+=xdat
COMPONENT_SOURCE_LIBRARIES+=HFL_DataMgr
COMPONENT_SOURCE_LIBRARIES+=HFL_DataMgrScriptLoader

endif

################################################
# PlayRecord clr harmonizer
################################################
ifeq ($(HARM_TYPE), prclr)
COMPONENT_SOURCE_LIBRARIES+=xtvharm_g4_$(HARM_TYPE)
ifeq ($(XADS), on)
ifeq ($(NDS_PLATFORM), dsnh)
COMPONENT_SOURCE_LIBRARIES+=xple
endif
endif
COMPONENT_SOURCE_LIBRARIES+=porting
COMPONENT_SOURCE_LIBRARIES+=xosglue
COMPONENT_SOURCE_LIBRARIES+=xtvfs
COMPONENT_SOURCE_LIBRARIES+=rhl
COMPONENT_SOURCE_LIBRARIES+=mdi
COMPONENT_SOURCE_LIBRARIES+=xdebug$(DT)
COMPONENT_SOURCE_LIBRARIES+=xdat
COMPONENT_SOURCE_LIBRARIES+=HFL_DataMgr
COMPONENT_SOURCE_LIBRARIES+=HFL_DataMgrScriptLoader
ifeq ($(PDL), on)
	COMPONENT_SOURCE_LIBRARIES+=mediastreamer
	COMPONENT_SOURCE_LIBRARIES+=flm
endif
endif

################################################
# PlayRecord scr harmonizer
################################################
ifeq ($(HARM_TYPE), prscr)
ifeq ($(PDL), on)
COMPONENT_SOURCE_LIBRARIES+=mediastreamer
COMPONENT_SOURCE_LIBRARIES+=flm
COMPONENT_SOURCE_LIBRARIES+=impexp
endif
COMPONENT_SOURCE_LIBRARIES+=xtvharm_g4_$(HARM_TYPE)
ifeq ($(XADS), on)
ifeq ($(NDS_PLATFORM), dsnh)
COMPONENT_SOURCE_LIBRARIES+=xple
endif
endif
ifeq ($(XADS), on)
ifeq ($(NDS_PLATFORM), dcnt)
COMPONENT_SOURCE_LIBRARIES+=xple
endif
endif

COMPONENT_SOURCE_LIBRARIES+=xosglue
COMPONENT_SOURCE_LIBRARIES+=xtvfs
COMPONENT_SOURCE_LIBRARIES+=rhl
COMPONENT_SOURCE_LIBRARIES+=mdi
COMPONENT_SOURCE_LIBRARIES+=xdebug$(DT)
COMPONENT_SOURCE_LIBRARIES+=xdat
COMPONENT_SOURCE_LIBRARIES+=verifier_harm_g4
COMPONENT_SOURCE_LIBRARIES+=HFL_DataMgr
COMPONENT_SOURCE_LIBRARIES+=HFL_DataMgrScriptLoader
ifeq ($(PDL), on)
	COMPONENT_SOURCE_LIBRARIES+=mediastreamer
	COMPONENT_SOURCE_LIBRARIES+=flm
endif
endif


include $(NDS_ROOT)/library.mk
###################
# End of makefile #
###################


