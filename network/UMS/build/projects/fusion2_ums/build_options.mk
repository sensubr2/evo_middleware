# Set components build types
#
#NDS_BUILD_TYPE_gfx=debug
#NDS_BUILD_TYPE_cappres=release
#NDS_BUILD_TYPE_sim=release

# Set different options for different components
# Some of these options were set in 
# $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
# and should now be defined here because they could have
# impacts on the component makefile

#NDS_GCOV_gfx=YES
#NDS_LINT_sim=YES

# DO NOT REMOVE THE FOLLOWING INCLUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk
