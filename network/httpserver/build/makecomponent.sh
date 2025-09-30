#! /bin/bash
##
# Example makecomponent.sh script. This one is built around HTTPSERVER
# (c)2010 NDS Ltd
#
# Authors P.Thomas
##

# Default the build root in case anyone forgets it
if [ `uname` != "Linux" ]; then
    NDS_BUILD_ROOT="/cygdrive/d/build/httpserver"
else
    NDS_BUILD_ROOT=`pwd`/buildroot/httpserver
fi 
# defaults for items that will not change for this component
#NDS_BUILD_TYPE="release_dbg"

#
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
TARGET_PLATFORMS=(fupv-nds0201 0 NDS_INTEL_X86_NATIVE " " darwin BASESET PRODUCT_DVB_MH_HD_PVR)

# DO NOT REMOVE THIS LINE
source scripts/make_component/gen_makecomponent.sh

#
# Parameters that may depend on the target can be defined here
# At this stage NDS_PLATFORM or NDS_MW_PROJECT are available:
#
NDS_BUILD_PROJECT="fusion2_httpserver"
NDS_BOOT_PROCESS="SCD_Process"

#
# If you have a component THAT DOES NOT FOLLOW THE USUAL RULES for LINT or GCOV
# (run Lint on files in src and test subdirectories, run GCOV on files in src subdirectories)
# you can specify your LINT or GCOV string.
#
# PLEASE MAKE SURE THIS IS REALLY NECESSARY FOR YOUR COMPONENT
#
    
#LINT_STRING="NDS_LINT_httpserver=$LINT_OUT"
#GCOV_STRING="NDS_GCOV_httpserver=YES"
        
# It is possible to define here actions to perform after the build
# By returning a value different from 0 in case of error,
# the global script will exit with the same error number
# Please don't use the code error 1, which is already used for
# build failure
postbuild()
{
  return 0
}


# DO NOT REMOVE THIS LINE
run_make
