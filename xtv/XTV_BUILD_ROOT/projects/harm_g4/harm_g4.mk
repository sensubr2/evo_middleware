ETC_SEPARATOR:=$(XTV_FEATURE_SETS_PATH)/etc/separator.mk

#if the compilation us done in the fullstack
ifeq ($(strip $(wildcard $(NDS_ROOT)/HARM_G4/nds/xtvser/test_tools/xtvharm_g4/platforms/harm_$(NDS_PLATFORM).mk)),) 
-include $(NDS_ROOT)/$(TARGET)/nds/xtvser/test_tools/xtvharm_g4/platforms/harm_$(NDS_PLATFORM).mk
else
#for compiling from harm_g4 tree
-include $(NDS_ROOT)/HARM_G4/nds/xtvser/test_tools/xtvharm_g4/platforms/harm_$(NDS_PLATFORM).mk
endif

XTV_FEATURES=$(XTV_FEATURE_SETS_PATH)/xtv6/power_save_on.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/targets/$(TARGET)/$(TARGET).mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/debug_default.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/harmonizer/harm_g4.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/harmonizer/harm_g4_debug.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/devman_debug.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/psc_debug.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xpush_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/rcm_project_flavor.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/init_timeout.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/xr_n_r.mk  $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/def_optional.mk $(ETC_SEPARATOR)


#Generating file of all xtv features
$(warning $(shell cat $(XTV_FEATURES) >  $(XTV_FEATURE_SETS_PATH)/genflags.mk))

include $(XTV_FEATURE_SETS_PATH)/genflags.mk	
include $(XTV_FEATURE_SETS_PATH)/xtv6/comp_optional.mk


LOCAL_COMPONENTS += $(harmonizer_path)

LOCAL_COMPONENTS := $(LOCAL_COMPONENTS:%=$(NDS_PLATFORM_TREE)/nds/%)

EXTRA_TARGETS=  