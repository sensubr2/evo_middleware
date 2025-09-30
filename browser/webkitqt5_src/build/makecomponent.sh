#! /bin/bash

##
# Example makecomponent.sh script.
# (c)2010 NDS Ltd
#
# Authors P.Thomas
##

export CLEAN


##################################################################################################################
# It is possible to define one's own targets. 
# Targets which have the same name and variant as exisiting ones WILL OVERRIDE the ones defined by the generic build system
# This may be necessary in case one needs to use a different NDS_MW_PROJECT for instance
# variant may be used to run different builds and tests on the same configuration (in this case it will usually be the 
# NDS_MW_PROJECT which will changed)
# 
# It is possible to create component specific NDS_MW_PROJECT. Templates are avialable in the build/scripts/templates directory
# Make sure that the name is not the same as an official NDS_MW_PROJECT and store it in the $(NDS_BUILD_PROJECT) directory
#
# Params here are target name, variant, NDS_PLATFORM, target args, NDS_VGV_PROJECT, configuration profile, NDS_MW_PROJECT
#
##################################################################################################################
#TARGET_PLATFORMS=(skpd-sbs0102 1 NDS_INTEL_X86_WIN_STBS_02 " " darwin BASESET BSKYB_HD_PVR
#                  fupd-nat0302 0 NDS_INTEL_X86_NATIVE " " darwin BASESET PRODUCT_XSI_HD_PVR
#                  fupv-pac0302 2 FUSION_PACE865_BCM7335_LNUX_01 " " gpvr BASESET  PRODUCT_DVB_MH_HD_PVR)


TARGET_PLATFORMS=(UPC-CISGRVGW-01 1 UPCH_CISCOUGW1726_INTELGRV_LNUX_01 " " darwin BASESET UPC_GATEWAY )


##################################################################################################################
# When using the -a or --all option, it is possible to override the default list of targets and build types
# that will be run for the different builds.
# To do so, uncomment the below lists, and fill them with the required values
##################################################################################################################
# all_targets='fupd-pac0302 fupv-pac0302 fug1-sam0601'
# all_build_types='debug release_dbg release'


# DO NOT REMOVE THIS LINE
source scripts/make_component/gen_makecomponent.sh

# set make target to "all", remove "version_files" target
EXTRA="$EXTRA MAKECMDGOALS=all VERSION_FILES=NO"

##################################################################################################################
# Parameters that may depend on the target can be defined here
# At this stage, TARGET_NAME, NDS_PLATFORM, NDS_VGV_PROJECT and NDS_MW_PROJECT are available:
#
##################################################################################################################
component_settings()
{
    # Default the build root in case anyone forgets it
    if [ "X$NDS_BUILD_ROOT" == "X" ] ; then
        if [ `uname` != "Linux" ]; then
            NDS_BUILD_ROOT="/cygdrive/d/build/${TARGET_NAME}"
        else
            NDS_BUILD_ROOT=`pwd`/buildroot/${TARGET_NAME}
        fi
    fi 

    NDS_BUILD_PROJECT="fusion2_webkitqt5"
    NDS_BOOT_PROCESS="SCD_Process"
}

##################################################################################################################
# If you have a component THAT DOES NOT FOLLOW THE USUAL RULES for LINT or GCOV
# (run Lint on files in src and test subdirectories, run GCOV on files in src subdirectories)
# you can specify your LINT or GCOV string.
#
# PLEASE MAKE SURE THIS IS REALLY NECESSARY FOR YOUR COMPONENT
#
##################################################################################################################
#LINT_STRING="NDS_LINT_memman=$LINT_OUT"
#GCOV_STRING="NDS_GCOV_gfx_scaler=YES"

#Only on non Linux platforms do we run lint
if [ `uname` != "Linux" ]; then
    LINT_STRING="NDS_LINT:=xml"
    if [ "x${PLATFORM_ARGS}" = "x" ]; then
         PLATFORM_ARGS=$LINT_STRING
    else
         PLATFORM_ARGS=${PLATFORM_ARGS/%/ $LINT_STRING}
    fi
fi

##################################################################################################################
# In case the generic text displayed to run your test
# is not convenient, it is possible to override it
# in a display_test function
##################################################################################################################
display_test()
{
    echo ""
    echo "**********************************************************"
    echo "      This is the end...                                  "
    echo "**********************************************************"
    echo ""
}

##################################################################################################################
# It is possible to define here actions to perform after the build
# By returning a value different from 0 in case of error,
# the global script will exit with the same error number
# Please don't use the code error 1, which is already used for
# build failure
##################################################################################################################
postbuild()
{
  return 0
}

# DO NOT REMOVE THIS LINE
run_make

