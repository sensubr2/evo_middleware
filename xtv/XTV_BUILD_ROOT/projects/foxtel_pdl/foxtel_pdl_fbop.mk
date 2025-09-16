include $(XTV_FEATURE_SETS_PATH)/xtv6/gt_extension.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/dtune.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/networking_auto_initialize.mk

XTV_PROJECT_DEFINES+= META_FOXTEL_IQ2

IXTV_TAR:= ixtv_real ixtv_stubs

AMS_IQ2_PATH:= ams_for_iq2
ams_path=ams_for_iq2

PTH_SPECIFIC_TARGETS=pth_specific