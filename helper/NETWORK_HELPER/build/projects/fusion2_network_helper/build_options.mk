# Avoid to add include path of CMS SYSTEM Libraries.
NDS_HELPER_BUILD=YES

# Set components build types
# For instance,
# NDS_TYPE_TYPE_gfx=debug


# Set different options for different components
# Some of these options were set in
# $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
# and should now be defined here because they could have
# impacts on the component makefile
# For instance,
# NDS_GCOV_gfx=YES
# NDS_LINT_sim=YES


# DO NOT REMOVE THE FOLLOWING INCLUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk
