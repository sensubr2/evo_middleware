#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME:=fsi_rprof

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk

COMPONENTS_DIR:=$(NDS_ROOT)/components

NDS_CODE_ORIGIN:=TF

include src.mk

#*********************************************************
# Compiler defines for this component
#*********************************************************

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/system_libraries/memman/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/presentation_services/gfx/inc

COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/fusion_system_integration/fsi_tools/src/RProf/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/fusion_system_integration/fsi_tools/src/RProf/RProf_Adaptation/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/fusion_system_integration/fsi_tools/src/RProf/RProf_CORE/dataio/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/fusion_system_integration/fsi_tools/src/RProf/RProf_CORE/features/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/fusion_system_integration/fsi_tools/src/RProf/RProf_CORE/session/src
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/fusion_system_integration/fsi_tools/src/user_agent
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/fusion_system_integration/fsi_tools/inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################
