########################
# ASM SUB MODULES  #                              
########################

LIBRARIES_DIR_asmlib_mgr := $(ASM_ROOT)/src/ASMlib/asmlib_mgr/src

LIBRARIES_DIR_signaling := $(ASM_ROOT)/src/ASMlib/signaling/src

LIBRARIES_DIR_asm_wrapper := $(ASM_ROOT)/src/ASMlib/wrapper/src

LIBRARIES_DIR_mpl := $(ASM_ROOT)/src/ASMlib/mpl/src

COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(COMPONENTS_INCLUDE)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(ASM_ROOT)/src/asmlib/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/cmcf/inc/sysinc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_hdi_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/api_4_0/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_core_4_0)
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/fdm/inc
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/information_services/fdm/inc/fdm_mhc

COMPONENT_CC_INHERITABLE_DEFINES := 
COMPONENT_CC_INHERITABLE_DEFINES += CAROUSEL_MHC

ifneq ($(NDS_BUILD_TYPE_asm),)
ifneq ($(NDS_BUILD_TYPE_asm), release)
	COMPONENT_CC_INHERITABLE_DEFINES += ASM_CONFIG_DEBUG_ON
endif
endif
