ETC_SEPARATOR:=$(XTV_FEATURE_SETS_PATH)/etc/separator.mk

XTV_FEATURES= $(XTV_FEATURE_SETS_PATH)/customers/directv/directv.mk $(ETC_SEPARATOR) \
 $(XTV_FEATURE_SETS_PATH)/xtv6/def_optional.mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/targets/$(TARGET)/$(TARGET).mk $(ETC_SEPARATOR) \
  $(XTV_FEATURE_SETS_PATH)/xtv6/xtv6_defaults.mk $(ETC_SEPARATOR) \


#Generating file of all xtv features
$(warning $(shell cat $(XTV_FEATURES) >  $(XTV_FEATURE_SETS_PATH)/genflags.mk))

include $(XTV_FEATURE_SETS_PATH)/genflags.mk
include $(XTV_FEATURE_SETS_PATH)/xtv6/comp_optional.mk
