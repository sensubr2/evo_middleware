########################
# ATM SUB MODULES  #                              
########################

LIBRARIES_DIR_atmlib := $(ATM_ROOT)/src/atmlib/atmlib/src

LIBRARIES_DIR_campman := $(ATM_ROOT)/src/atmlib/campman/src

LIBRARIES_DIR_carman := $(ATM_ROOT)/src/atmlib/carman/src

LIBRARIES_DIR_dpe := $(ATM_ROOT)/src/atmlib/dpe/src

LIBRARIES_DIR_dpg := $(ATM_ROOT)/src/atmlib/dpg/src

LIBRARIES_DIR_atmlib_mpl_cat := $(ATM_ROOT)/src/atmlib/atmlib_mpl_cat/src

LIBRARIES_DIR_atmlib_mpl_content := $(ATM_ROOT)/src/atmlib/atmlib_mpl_content/src

LIBRARIES_DIR_atmlib_mpl_profile_storage := $(ATM_ROOT)/src/atmlib/atmlib_mpl_profile_storage/src

LIBRARIES_DIR_atm_wrapper := $(ATM_ROOT)/src/atmlib/wrapper/src

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(COMPONENTS_INCLUDE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ATM_ROOT)/src/atmlib/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf/inc/sysinc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_api_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/fdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/fdm/inc/fdm_mhc

COMPONENT_CC_INHERITABLE_DEFINES := 
COMPONENT_CC_INHERITABLE_DEFINES += CAROUSEL_MHC

ifneq ($(NDS_BUILD_TYPE_atm),)
ifneq ($(NDS_BUILD_TYPE_atm), release)
	COMPONENT_CC_INHERITABLE_DEFINES += ATM_CONFIG_DEBUG_ON
endif
endif
