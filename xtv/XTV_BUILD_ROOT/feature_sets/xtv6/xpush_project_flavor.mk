
ifneq (,$(filter $(PROJ_NAME),skyit skyplus foxtel hot))
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XPUSH_SKY_FLAVOR
endif

ifeq ($(PROJ_NAME), mor)
XTV_PROJECT_DEFINES += XTVSER_CONFIG_XPUSH_MOR_FLAVOR
endif