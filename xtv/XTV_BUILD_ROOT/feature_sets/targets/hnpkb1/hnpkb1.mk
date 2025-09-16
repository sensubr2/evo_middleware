include $(XTV_FEATURE_SETS_PATH)/middleware/mhcore/mhcore.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/ms_on.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/mpeg4_support.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/paired_check.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/extended_event_info.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/oldest_network_event_has_lower_priority.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/ignore_eventid_change.mk

XTV_PROJECT_DEFINES+= XTVSER_CONFIG_PLATFORM_BCM7401
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_PLATFORM_NAME='\"BCM7401\"'
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_CPU_BCM_7401
XTV_PROJECT_DEFINES+= XTVSER_CONFIG_CPU_LITTLE_ENDIAN