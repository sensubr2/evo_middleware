
    COMPONENT_C_FILES+=src/vwss_sp.c
    COMPONENT_C_FILES+=src/vwss_sp_peripherals_req.c
    COMPONENT_C_FILES+=src/vwss_sp_peripherals_resp.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_ccs_req.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_ccs_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_ctx_cache.c


ifeq ($(FEATURE_REF_API_SUPPORT), used)
ifeq ($(FEATURE_ENABLE_REF_QUERY_BASED_COMPONENT_TESTING), used)
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_test_req.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_test_resp.c
endif
    COMPONENT_C_FILES+=src/middleware_api/src/vwss_sp_middleware_api_req.c
    COMPONENT_C_FILES+=src/middleware_api/src/vwss_sp_middleware_api_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_devices_req.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_devices_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_devices_settings_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_req.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_config_req.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_platform_req.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_platform_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_app_srv.c

ifeq ($(FEATURE_OPEN_APP_SUPPORT),used)
ifeq ($(FEATURE_VOD_DOWNLOAD_USING_CMDC),used)
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_vod_cmdc.c
endif
endif

ifeq ($(FEATURE_VOD_DLD_SUPPORT),used)
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_vod_booking.c
endif

ifeq ($(FEATURE_SYNC_LOCAL_PLANNER_TO_CLOUD),withshadow)
COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_linear_booking.c
endif
ifeq ($(FEATURE_SYNC_LOCAL_PLANNER_TO_CLOUD),withoutshadow)
COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_linear_booking.c
endif

#ifeq ($(FEATURE_CMAF_2_0), used)
#    COMPONENT_C_FILES+=plugins/cmaf_ref_plugin/src/cmaf_ref_plugin.cpp
#    COMPONENT_C_FILES+=plugins/cmaf_ref_plugin/src/dbus_interface.cpp
#endif
ifeq ($(FEATURE_UNIFIED_CONFLICT_HANDLING),used)
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_conflict.c
endif
ifeq ($(FEATURE_MEDIA_GATEWAY),used)
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_devices_play_session_resp.c
endif

    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_household_req.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_household_resp.c

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_notification.c
endif
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_user_profiles_req.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_user_profiles_resp.c
ifeq ($(FEATURE_OPEN_APP_SUPPORT), used)
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_devices_put_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_devices_async_resp.c
    COMPONENT_C_FILES+=src/ref_api/src/vwss_sp_ref_lib_pdl_resp.c
else
    COMPONENT_C_FILES+=legacy/src/vwss_sp_ref_devices_put_resp.c
    COMPONENT_C_FILES+=legacy/src/vwss_sp_ref_devices_async_resp.c
    COMPONENT_C_FILES+=legacy/src/vwss_sp_ref_lib_pdl_resp.c
endif
ifeq ($(FEATURE_PRIVATE_REF_API), used)
COMPONENT_C_FILES+=private/src/vwss_private_req.c
COMPONENT_C_FILES+=private/src/vwss_private_resp.c
endif
endif

    COMPONENT_C_FILES+=src/vso_api/vwss_sp_cmaf_services.c
    COMPONENT_C_FILES+=src/jspa/vwss_sp_jspa_req.c
    COMPONENT_C_FILES+=src/jspa/vwss_sp_jspa_resp.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_upm_req.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_upm_resp.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_hep_req.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_hep_resp.c

ifeq (used, $(strip $(FEATURE_VWS_NOTIFICATION_SERVER_SUPPORT)))
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_tms_req.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_tms_resp.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_ccs_notification.c
endif


ifeq ($(FEATURE_LEGACY_VSOAPI_SUPPORT), used)
    COMPONENT_C_FILES+=legacy/src/vwss_sp_ccs_put_resp.c
    COMPONENT_C_FILES+=legacy/src/vwss_ctx_cache.c
    COMPONENT_C_FILES+=legacy/src/vwss_sp_ccs_async_resp.c
else
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_ccs_put_resp.c
    COMPONENT_C_FILES+=src/vso_api/vwss_ctx_cache.c
    COMPONENT_C_FILES+=src/vso_api/vwss_sp_ccs_async_resp.c
endif

ifneq ($(FEATURE_LEGACY_VSOAPI_SUPPORT), used)

    COMPONENT_C_FILES+=src/vso_api/vwss_sp_pps.c
endif

ifeq (used, $(strip $(FEATURE_NOTIFICATION_SERVICES_SUPPORT)))
COMPONENT_C_FILES+= src/jspa/vwss_sp_jspa_router.c
endif
ifeq ($(strip $(FEATURE_CMAF)), used)
COMPONENT_C_FILES+= src/jspa/vwss_sp_jspa_cmaf.c
COMPONENT_C_FILES+= src/jspa/vwss_sp_jspa_cmaf_wi.c
COMPONENT_C_FILES+= src/vso_api/vwss_sp_cmaf_1_0_req.c
COMPONENT_C_FILES+= src/vso_api/vwss_sp_cmaf_1_0_resp.c
endif

