DUNASH_TARGET_PREFIX := ms

GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/../generic/inc/ms_deviceman.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/../generic/inc/ms_export.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/../generic/inc/ms_sys_init.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/misc_libraries/httpserver/inc/httpserver_api.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemobject/inc/systemobject.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemstring/inc/systemstring.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemlocator/inc/systemlocator.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemtime/inc/systemtime.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemlang/inc/systemlang.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/../generic/inc/mock_systemconfig.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/memman/inc/memman_api.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/system_libraries/systemutil/inc/systemutil_tbx_net.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/inc/msm_network.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/src/shared/inc/cnpmon.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/src/shared/inc/chunk_stat.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/src/shared/inc/meta_rpl.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/media_services/msm/src/shared/inc/xtvtypes.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/media_services/msm/src/shared/inc/meta_mst.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/media_services/msm/src/shared/inc/msm_acq_ms.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/media_services/msm/inc/msm_range.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/comms_services/ncm/inc/ncm_interface.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/components/comms_services/ncm/inc/ncm_session.h
GENERATOR_INPUT_HEADERS += $(NDS_ROOT)/../generic/simulators/metadata_sim/inc/mock_meta_mst.h

GENERATOR_INCLUDE_PATHS +=  \
	$(COMPONENTS_DIR)/darwin_system_platform_components/darwin_scm/inc \
	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemstring/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
	$(COMPONENTS_DIR)/system_libraries/systemconfig/inc \
	$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
	$(COMPONENTS_DIR)/system_libraries/memman/inc \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/system_libraries/ipc/inc \
	$(COMPONENTS_DIR)/comms_services/ncm/inc \
	$(COMPONENTS_DIR)/media_services/mcm/inc \
	$(COMPONENTS_DIR)/media_services/mdm/inc \
	$(COMPONENTS_DIR)/media_services/mpm/inc \
	$(COMPONENTS_DIR)/media_services/msm/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/shared/inc \
        $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/inc \
	$(COMPONENTS_DIR)/misc_libraries/httpserver/inc \
	$(COMPONENTS_DIR)/misc_libraries/http/inc \
	$(COMPONENTS_DIR)/misc_libraries/abr/inc \
	$(COMPONENTS_DIR)/media_services/camm/inc \
	$(COMPONENTS_DIR)/system_resource_management/pdm/inc \
	$(COMPONENTS_DIR)/security_services/vgv/$(NDS_VGV_PROJECT)/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/tests/cunit/inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/simulators/drm_vgc_sim/drm_inc \
	$(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/simulators/systemconfig_sim/inc \
	$(COMPONENTS_DIR)/misc_libraries/avcu/inc \
	$(COMPONENTS_DIR)/media_services/bem/inc \
	$(COMPONENTS_DIR)/media_services/camm/inc \
	$(COMPONENTS_DIR)/media_services/inc \
	$(COMPONENTS_DIR)/media_services/mcm/inc \
	$(COMPONENTS_DIR)/media_services/mdm/inc \
	$(COMPONENTS_DIR)/media_services/mpm/src/inc \
	$(COMPONENTS_DIR)/media_services/mpm/inc \
	$(COMPONENTS_DIR)/system_control_and_diagnostics/sysinit/inc \
	$(COMPONENTS_DIR)/system_libraries/diag/inc \
	$(COMPONENTS_DIR)/system_libraries/memman/inc \
	$(COMPONENTS_DIR)/system_libraries/systemalarm/inc \
	$(COMPONENTS_DIR)/system_libraries/systemconfig/inc \
	$(COMPONENTS_DIR)/system_libraries/systemcommon/inc \
	$(COMPONENTS_DIR)/system_libraries/systemitc/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlang/inc \
	$(COMPONENTS_DIR)/system_libraries/systemlocator/inc \
	$(COMPONENTS_DIR)/system_libraries/systemobject/inc \
	$(COMPONENTS_DIR)/system_libraries/systemtime/inc \
	$(COMPONENTS_DIR)/system_libraries/systemutil/inc \
	$(COMPONENTS_DIR)/system_libraries/ipc/inc \
	$(COMPONENTS_DIR)/system_resource_management/ssm/inc \
	$(addprefix $(COMPONENTS_DIR)/media_services/msm/src/mediastreamer/, $(CPPINCLUDES)) 
