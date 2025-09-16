
GENERATOR_CONFIG_LIST_FILES :=
GENERATOR_INPUT_HEADERS     :=

##############################################################################
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/inc/msm_deviceman.h
#GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/inc/msm_sp.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/processes/labrat_mediastreamer_process/helpers/lrt_hooks.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/processes/labrat_mediastreamer_process/helpers/lrt_msm_sp.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/inc/msm.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/processes/labrat_mediastreamer_process/helpers/lrt_msm_range.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_control_and_diagnostics/sysinit/inc/sysinit_api.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemobject/inc/systemobject.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemobject/inc/systemobject_esi.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemstring/inc/systemstring.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemlocator/inc/systemlocator.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/mediastreamer_internal/simulators/smp_stub/inc/pmt.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/mediastreamer_internal/simulators/smp_stub/inc/grid.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/mediastreamer_internal/simulators/smp_stub/inc/catalog.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/mediastreamer_internal/simulators/smp_stub/inc/xcon.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/mediastreamer_internal/simulators/smp_stub/inc/mscdl.h

GENERATOR_CONFIG_LIST_FILES += $(addprefix $(CONFIG_DIR)/api_func_list_files/, $(patsubst %.h, %.lst, $(notdir $(GENERATOR_INPUT_HEADERS))))

COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/processes/labrat_mediastreamer_process/helpers/
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/media_services/mcm/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/media_services/msm/inc
#COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/media_services/msm/xtv_temp/inc
#COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/media_services/msm/src/mediastreamer/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/media_services/msm/src/shared/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/media_services/msm/mediastreamer_internal/simulators/smp_stub/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_control_and_diagnostics/sysinit/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/system_libraries/diag/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/infrastructure/systemlocator/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/infrastructure/systemobject/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/infrastructure/systemlang/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/infrastructure/systemcommon/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/infrastructure/systemstring/inc
COMPONENT_INCLUDE_PATHS += $(NDS_ROOT)/components/infrastructure/systemtime/inc


GENERATOR_INCLUDE_PATHS+=$(addprefix -I, $(COMPONENT_INCLUDE_PATHS))

#GENERATOR_INCLUDE_PATHS+= -I$(NDS_PLATFORM_DIR)/inc
#GENERATOR_INCLUDE_PATHS+=$(addprefix -I, $(LOCAL_PLATFORM_INCLUDE_PATHS))
GENERATOR_INCLUDE_PATHS+= -I$(LRT_DIR)/target/inc


#####################################################################################
# DO NOT CHANGE BELOW HERE
#####################################################################################
COMPONENT_INCLUDE_PATHS += $(LRT_DIR)/src/host/native/inc
GENERATOR_INPUT_HEADERS += $(LRT_DIR)/src/host/native/inc/lrt_ctl.h
GENERATOR_CONFIG_LIST_FILES += $(CONFIG_DIR)/api_func_list_files/lrt_ctl.lst
