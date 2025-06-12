#! /bin/bash

##
# Example makecomponent.sh script.
# (c)2010 NDS Ltd
#
# Authors P.Thomas
##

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


##################################################################################################################
# When using the -a or --all option, it is possible to override the default list of targets and build types
# that will be run for the different builds.
# To do so, uncomment the below lists, and fill them with the required values
##################################################################################################################
# all_targets='fupd-pac0302 fupv-pac0302 fug1-sam0601'
# all_build_types='debug release_dbg release'

API_BUILDROOT=$2

# DO NOT REMOVE THIS LINE
source scripts/make_component/gen_makecomponent.sh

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

    NDS_BUILD_PROJECT="abr_test_harness"
    NDS_BOOT_PROCESS="SCD_PROCESS"
    
    # BSKYB_HD_PVR_FOB no longer exists, but BSKYB_HD_PVR does the job for our purposes
    if [ "$NDS_MW_PROJECT" == "BSKYB_HD_PVR_FOB" ] ; then
        NDS_MW_PROJECT=BSKYB_HD_PVR
    fi	
	
    export LIBCURL_DIR=`pwd`/components/third_party_libraries/libcurl/
    export ABR_TEST_DIR=`pwd`/../test/
    export RUN_TESTS_DIR=`pwd`
    export BUILD_DIR=`pwd`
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
#GCOV_STRING="NDS_GCOV_memman=YES"

##################################################################################################################
# In case the component want to add to the generic help message specific help message,
# It is possible to define the function local_help here
##################################################################################################################
#local_help()
#{

#}

##################################################################################################################
# In case the generic text displayed to run your test
# is not convenient, it is possible to override it
# in a display_test function
##################################################################################################################
display_test()
{
    # if we are on Linux, we'll get the host IP to use later for launch strings
    if [ `uname` == "Linux" ]; then
        HOST_IP=`/sbin/ifconfig eth0 | awk '/addr:(\w)/ {print $2}' | awk -F":" '{print $2}'`
    fi
    echo ""
    echo "**********************************************************"
    echo "To run test enter the following from the STB login prompt:"
    echo "root"
    echo "mkdir /host"
    echo "mount ${HOST_IP}:${NDS_BUILD_ROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN} /host"
    echo "ulimit -c unlimited"
    echo "/host/component_startup.sh"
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
    # Removing HttpContentDownload.h and other public HttpClient header files from .deps files.
    # This is done so that APIs from HttpContentDownload.h and other headers would not be included in CI GCOV API scan, 
    # as these APIs are only implemented in ABR component tests, and would be shown as "Not Reported".

    if [ -d ${API_BUILDROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/${NDS_BUILD_TYPE}/components/common_middleware/abr/src/ ]; then
        PREVIOUS_LOCATION=$PWD
        cd ${API_BUILDROOT}/${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}/${NDS_BUILD_TYPE}/components/common_middleware/abr/ 
        echo "Removing Http headers from .deps files in $PWD"

        find src -name "*.deps" -printf "Processing %P ...\n" -exec sed --in-place 's/..\inc\/Http.*\.h//' '{}' \;

        find test -name "*.deps" -printf "Removing %P ...\n" -delete

        cd ${PREVIOUS_LOCATION}
    fi

    return 0
}

# DO NOT REMOVE THIS LINE
run_make
