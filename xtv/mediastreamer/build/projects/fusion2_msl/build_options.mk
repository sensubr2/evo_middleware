# Set components build types

# Set different options for different components
# Some of these options were set in 
# $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
# and should now be defined here because they could have 
# impacts on the component makefile

# remove unnecessary debug from stdout
#NDS_BUILD_TYPE_storage_helper_api=debug
#NDS_BUILD_TYPE_storage_osi_utilities_api=debug
#NDS_BUILD_TYPE_ip_helper_api=debug
#NDS_BUILD_TYPE_ip_osi_utilities_api=debug
#NDS_BUILD_TYPE_usb_helper=debug
#NDS_BUILD_TYPE_hotplug_helper=debug

#ifeq ($(NDS_PLATFORM),SKYD_PACE866S_BCM7335_LNUX_01)
#  NDS_BUILD_TYPE_SYSINIT_CLIENT=release_dbg
#endif

# DO NOT REMOVE THE FOLLOWING INCLUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk


