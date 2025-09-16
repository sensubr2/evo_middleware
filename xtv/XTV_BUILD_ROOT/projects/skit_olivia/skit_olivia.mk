ETC_SEPARATOR:=$(XTV_FEATURE_SETS_PATH)/etc/separator.mk

XTV_FEATURES= $(XTV_FEATURE_SETS_PATH)/customers/skit/skit.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/targets/$(TARGET)/$(TARGET).mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/debug_default.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/series.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/bgtask_utility.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/push.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/rembook.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/support_genesis.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/multi_stream_recording.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/paired_check.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/otv_carousel.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/extended_synopsis.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/power_save_on.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xr_n_r.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xtv6_defaults.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/mdi_c2s.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/newbdom_ddc_active.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_rollback_3.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/no_component_serial_out.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/devman_debug.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/psc_debug.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/activate_tdate.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/single_dtt_support.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/delay_power_off.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xpush_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/rcm_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/init_timeout.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/ippv_support.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/ams.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xdb_no_flash_to_disk_at_sleep.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/def_optional.mk $(ETC_SEPARATOR)

#Generating file of all xtv features
$(warning $(shell cat $(XTV_FEATURES) > $(XTV_FEATURE_SETS_PATH)/genflags.mk))

include $(XTV_FEATURE_SETS_PATH)/genflags.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/comp_optional.mk

LOCAL_COMPONENTS += $(ams_path)
LOCAL_COMPONENTS += $(ocodebridge_path)
LOCAL_COMPONENTS += $(coreporting_skit_path)
LOCAL_COMPONENTS += $(xcatalog_path) 
LOCAL_COMPONENTS += $(xpvr_path) 
LOCAL_COMPONENTS += $(xpsched_path) 
LOCAL_COMPONENTS += $(xinit_path) 
LOCAL_COMPONENTS += $(bgtask_path) 
LOCAL_COMPONENTS += $(xtv_version_path) 
LOCAL_COMPONENTS += $(mdi_path) 
LOCAL_COMPONENTS += $(rhl_path) 
LOCAL_COMPONENTS += $(xclient_path) 
LOCAL_COMPONENTS += $(rcm_path) 
LOCAL_COMPONENTS += $(xutils_path) 
LOCAL_COMPONENTS += $(deviceman_path)
LOCAL_COMPONENTS += $(newbdom_path) 
LOCAL_COMPONENTS += $(series_path) 
LOCAL_COMPONENTS += $(xdb_path) 
LOCAL_COMPONENTS += $(xsetup_path) 
LOCAL_COMPONENTS += $(rembook_path) 
LOCAL_COMPONENTS += $(xdat_path)
LOCAL_COMPONENTS += $(vgk_path)
LOCAL_COMPONENTS += $(cridres_path)
LOCAL_COMPONENTS += $(xpush_path)
LOCAL_COMPONENTS += $(xutils_high_path)

ifneq ($(strip $(NDS_PLATFORM_TREE)),)
LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM_TREE)/$(NDS)/%)
else
LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM)/$(NDS)/%)
endif