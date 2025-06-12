# This file should be inculded by component's library_options.mk in case that component needs support of the functionality provided by the specific manufacturer shared libraries

ifneq (, $(FUSION_PROFILE_DEFINES))
    ifeq (NETWORK_GATEWAY_INTERFACE, $(findstring NETWORK_GATEWAY_INTERFACE, $(FUSION_PROFILE_DEFINES)))
        ifeq (, $(strip $(PLATFORM_HELPER_LIBS)))
                COMPONENT_HELPER_SHARED_LIBS += $(PLATFORM_NGI_COMMON_SHARED_LIBS)
            endif
         endif
else
    LOCAL_MSG=: FUSION_PROFILE_DEFINES is empty. assumes that you are not building Fusion MW.
    $(call WARNING,LOCAL_MSG)
    COMPONENT_HELPER_SHARED_LIBS += $(PLATFORM_NGI_COMMON_SHARED_LIBS)
endif
