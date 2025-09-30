
    COMPONENT_C_FILES+=src/vwss.c
    COMPONENT_C_FILES+=src/vwss_api.c
ifeq ($(FEATURE_TREBLE_SUPPORT), used)
    COMPONENT_C_FILES+=src/vwss_hidl_api.c
endif
    COMPONENT_C_FILES+=src/vwss_rest_req.c
    ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
    ifneq (used, $(strip $(FEATURE_TRANSCODING_OVER_UPNP)))
    COMPONENT_C_FILES+=src/vwss_transcoder.c
    endif
    endif
    COMPONENT_C_FILES+=src/utils/vwss_cfg.c
    COMPONENT_C_FILES+=src/utils/vwss_conv.c
    COMPONENT_C_FILES+=src/utils/vwss_diag.c
    COMPONENT_C_FILES+=src/utils/vwss_sp_util.c
    COMPONENT_C_FILES+=src/utils/vwss_util.c
    COMPONENT_C_FILES+=src/utils/vwss_thr_handler.c
    COMPONENT_C_FILES+=src/utils/vwss_thr_server.c


ifeq ($(FEATURE_REF_API_SUPPORT), used)
ifeq ($(FEATURE_CMAF_2_0), used)
    COMPONENT_C_FILES+=plugins/cmaf_ref_plugin/src/cmaf_ref_plugin.cpp
    COMPONENT_C_FILES+=plugins/cmaf_ref_plugin/src/dbus_interface.cpp
endif
endif
