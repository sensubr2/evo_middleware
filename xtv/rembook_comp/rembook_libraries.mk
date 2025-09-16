########################
# REMBOOK SUB MODULES  #                              
########################
LIBRARIES_MAKEDIR_cmdhist := $(XTV_PATH)/xtvser/rembook/cmdhist/src
LIBRARIES_OUTDIR_cmdhist := $(XTV_PATH)/xtvser/rembook/cmdhist

COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += $(COMPONENT_CC_DEFINES_DEBUG) XDEBUG_LAB_COMPILE_LEVEL
endif

ifeq ($(NDS_PLATFORM),mbot)
  COMPONENT_CC_OPTIONS_ADD=--quit_after_warnings
endif
  
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif

ifdef MILS
  COMPONENT_CC_DEFINES += XDEBUG_MILESTONES
endif

