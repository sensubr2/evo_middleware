# Set components build types
# For instance,
#NDS_BUILD_TYPE_diag_svr=debug


# Set different options for different components
# Some of these options were set in
# $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
# and should now be defined here because they could have
# impacts on the component makefile
# For instance,
# NDS_GCOV_gfx=YES
# NDS_LINT_sim=YES

#NDS_GCOV_upnp_common=YES
NDS_LINT_upnp_common=YES

#NDS_GCOV_upnp=NO
NDS_LINT_upnp=YES


#NDS_GCOV_SCD_Process=NO
#NDS_LINT_SCD_Process=YES

# DO NOT REMOVE THE FOLLOWING INCLUDE
include $(NDS_ROOT)/projects/fusion2/build_options.mk
