include $(XTV_FEATURE_SETS_PATH)/xtv6/gt_extension.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/dtune.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/networking_auto_initialize.mk

LOCAL_COMPONENTS+= $(ams_path)

IXTV_TAR:= ixtv_real