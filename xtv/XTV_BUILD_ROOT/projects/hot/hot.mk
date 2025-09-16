ETC_SEPARATOR:=$(XTV_FEATURE_SETS_PATH)/etc/separator.mk

XTV_FEATURES= $(XTV_FEATURE_SETS_PATH)/customers/hot/hot.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/targets/$(TARGET)/$(TARGET).mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/debug_default.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xtv6_defaults.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/def_optional.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xpush_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/rcm_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/init_timeout.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_rollback_3.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/power_save_off.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/push.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/mlc_xtvcrsl_supported.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xtv_dedicated_task.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/multi_language_support.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/set_mw_config.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/comp_optional.mk $(ETC_SEPARATOR) 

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
LOCAL_COMPONENTS += $(xinit_path) 
LOCAL_COMPONENTS += $(ocodebridge_path)
LOCAL_COMPONENTS += $(series_path) 
LOCAL_COMPONENTS += $(cridres_path)
LOCAL_COMPONENTS += $(coreporting_path)
LOCAL_COMPONENTS += $(xdat_path)
LOCAL_COMPONENTS += $(xutils_high_path)

LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM_TREE)/$(NDS)/%)
