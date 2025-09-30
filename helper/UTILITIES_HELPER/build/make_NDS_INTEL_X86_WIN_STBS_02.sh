#! /bin/sh

# NDS_PROJECT=fusion2_storage_helper or fusion2_storage_utilities
# NDS_BUILD_TYPE_storage_helper_api=debug or release for storage helper
# NDS_BUILD_TYPE_storage_osi_utilities_api=debug or release for storage utilities
# NDS_ROOT=/view/bgiordan_STORAGE_HELPER_MAIN/$(pwd)
# STORAGE_OPTION=mem_help
if [ "`uname`" = "Linux" ]; then
BUILD_DIR=`pwd`
else
BUILD_DIR=D:/tmp/build/iptunnel_helper
fi

rm -rf $BUILD_DIR/NDS_INTEL_X86_WIN_STBS_02

./make_platform.sh                  \
NDS_BUILD_ROOT=$BUILD_DIR            \
NDS_PLATFORM=NDS_INTEL_X86_WIN_STBS_02 \
$*


