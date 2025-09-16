
ifneq (,$(filter $(PROJ_NAME),skyit skyplus))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_RCM_SKY_FLAVOR
endif
ifneq (,$(filter $(PROJ_NAME),foxtel hot))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_RCM_FOXTEL_FLAVOR
endif
ifeq ($(PROJ_NAME), mor)
XTV_PROJECT_DEFINES += XTVSER_CONFIG_RCM_MOR_FLAVOR
endif