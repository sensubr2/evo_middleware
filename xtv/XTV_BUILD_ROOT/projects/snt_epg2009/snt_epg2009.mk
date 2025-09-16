ETC_SEPARATOR:=$(XTV_FEATURE_SETS_PATH)/etc/separator.mk

XTV_FEATURES= $(XTV_FEATURE_SETS_PATH)/customers/skynz/skynz.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/targets/$(TARGET)/$(TARGET).mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/debug_default.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/push.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/series.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xr_n_r.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xtv6_defaults.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/rembook.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/ams.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/bgtask_utility.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/power_save_on.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/ixtv.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/dtune.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/green_power_management.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/mlc_xtvcrsl_supported.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/bdom_recovery_timeout.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/gt_extension.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_rollback_3.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/subscription_update.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/devman_debug.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/psc_debug.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/def_optional.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/event_time_range_in_sec.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xpush_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/rcm_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/quota_snt_epg2009.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/init_timeout.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/ippv_support.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_rollback_3.mk $(ETC_SEPARATOR)

#Generating file of all xtv features
$(warning $(shell cat $(XTV_FEATURES) >  $(XTV_FEATURE_SETS_PATH)/genflags.mk))

include $(XTV_FEATURE_SETS_PATH)/genflags.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/comp_optional.mk

LOCAL_COMPONENTS += $(newbdom_path) 
LOCAL_COMPONENTS += $(xcatalog_path) 
LOCAL_COMPONENTS += $(xpvr_path) 
LOCAL_COMPONENTS += $(xpsched_path) 
LOCAL_COMPONENTS += $(bgtask_path) 
LOCAL_COMPONENTS += $(xtv_version_path)
LOCAL_COMPONENTS += $(mdi_path) 
LOCAL_COMPONENTS += $(rhl_path) 
LOCAL_COMPONENTS += $(xclient_path) 
LOCAL_COMPONENTS += $(rcm_path) 
LOCAL_COMPONENTS += $(xpush_path) 
LOCAL_COMPONENTS += $(xutils_path) 
LOCAL_COMPONENTS += $(deviceman_path) 
LOCAL_COMPONENTS += $(xdb_path)
LOCAL_COMPONENTS += $(xsetup_path) 
LOCAL_COMPONENTS += $(rembook_path)   
LOCAL_COMPONENTS += $(xinit_path) 
LOCAL_COMPONENTS += $(ocodebridge_path)
LOCAL_COMPONENTS += $(series_path) 
LOCAL_COMPONENTS += $(cridres_path)
LOCAL_COMPONENTS += $(coreporting_path)
LOCAL_COMPONENTS += $(xdat_path)
LOCAL_COMPONENTS += $(xutils_high_path)

LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM)/$(NDS)/%)