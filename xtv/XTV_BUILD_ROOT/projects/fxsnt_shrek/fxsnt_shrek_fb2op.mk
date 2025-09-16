include $(XTV_FEATURE_SETS_PATH)/xtv6/ixtv.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/debug_default.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/networking_auto_initialize.mk
include $(XTV_FEATURE_SETS_PATH)/customers/foxtel/foxtel.mk

XTV_PROJECT_DEFINES += FOXTEL_7401_IQ2_2SR
XTV_PROJECT_DEFINES += XDEBUG_CONFIG_NETWORKING
XTV_PROJECT_DEFINES += XHDDLOWTESTABORTASYNCH_STUB
	
IXTV_TAR:= ixtv_real
LOCAL_COMPONENTS+= $(ams_path)