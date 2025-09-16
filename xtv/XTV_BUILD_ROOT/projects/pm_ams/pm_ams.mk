ETC_SEPARATOR:=$(XTV_FEATURE_SETS_PATH)/etc/separator.mk

XTV_FEATURES= $(XTV_FEATURE_SETS_PATH)/customers/foxtel/foxtel.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/targets/$(TARGET)/$(TARGET).mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/def_optional.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xpush_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/rcm_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/init_timeout.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/comp_optional.mk $(ETC_SEPARATOR) 

#Generating file of all xtv features
$(warning $(shell cat $(XTV_FEATURES) > $(XTV_FEATURE_SETS_PATH)/genflags.mk))

include $(XTV_FEATURE_SETS_PATH)/genflags.mk

LOCAL_COMPONENTS := ams

ifneq ($(strip $(NDS_PLATFORM_TREE)),)
LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM_TREE)/$(NDS)/%)
else
LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM)/$(NDS)/%)
endif