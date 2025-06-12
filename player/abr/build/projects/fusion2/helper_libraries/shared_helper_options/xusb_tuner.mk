# This file should be inculded by component's library_options.mk in case that component needs support of the functionality provided by the specific manufacturer shared libraries

ifneq (, $(FUSION_PROFILE_DEFINES))
    ifeq (USBTUNER_SUPPORTED, $(findstring USBTUNER_SUPPORTED, $(FUSION_PROFILE_DEFINES)))
        ifeq (, $(strip $(PLATFORM_HELPER_LIBS)))
            ifeq (, $(strip $(PLATFORM_XUSB_TUNER_SHARED_LIBS)))
                $(error "PLATFORM_XUSB_TUNER_SHARED_LIBS wasn't defined for $(NDS_PLATFORM). Please contact the platform owner in order to solve this problem.")
            else
                COMPONENT_HELPER_SHARED_LIBS += $(PLATFORM_XUSB_TUNER_SHARED_LIBS)
            endif
         endif
    endif
else
    LOCAL_MSG=: FUSION_PROFILE_DEFINES is empty. assumes that you are not building Fusion MW.
    $(call WARNING,LOCAL_MSG)
    COMPONENT_HELPER_SHARED_LIBS += $(PLATFORM_XUSB_TUNER_SHARED_LIBS)
endif
