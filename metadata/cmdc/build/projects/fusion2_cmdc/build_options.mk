# Set component build types

NDS_BUILD_TYPE_cmdc=debug
NDS_BUILD_TYPE_hep=debug

# Set other options
# Some of these options were set in $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
# and should now be defined here because they could have
# an impact on the component makefile

#NDS_GCOV_cmdc=YES
#NDS_LINT_cmdc=YES

# If some NDS_GCOV_xxx is set to YES, NDS_LINK_GCOV must be set to YES.
#NDS_LINK_GCOV=YES

# DO NOT REMOVE THE FOLLOWING INCLUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk

