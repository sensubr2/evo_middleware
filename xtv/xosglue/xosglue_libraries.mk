########################
# XOSGLUE SUB MODULES  #                              
########################
LIBRARIES_MAKEDIR_xosglue_$(OS) := $(XTV_PATH)/xtvser/xosglue/$(OS)/src
LIBRARIES_OUTDIR_xosglue_$(OS) := $(XTV_PATH)/xtvser/xosglue$(IP)/$(OS)

COMPONENT_INCLUDE_PATHS += ../inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xosglue/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xosglue/export
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/xosglue/general/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(XTV_PATH)/include

COMPONENT_CC_DEFINES += 

ifeq ($(NDS_BUILD_TYPE), debug)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif
ifeq ($(NDS_BUILD_TYPE), debug_fld)
  COMPONENT_CC_DEFINES += XDEBUG_FLD_COMPILE_LEVEL
endif

ifeq ($(NDS_PROJECT),orchid)
  COMPONENT_CC_DEFINES += XOSGLUE_FOR_ORCHID
endif

