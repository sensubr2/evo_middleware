#!/bin/bash

case `uname` in
    Linux)
        OUTPUT_DIR=/tmp/IP_HELPER
        NDS_TARGETS_liba="NDS_INTEL_X86_NATIVE SAM_BCM_MIPS4K_LNUX_DARWIN_02 NDS_INTEL_X86_WIN_STBS_01"
        NDS_TARGETS_lib="PHI_STM_ST20_OS20_GNS_01"
        NDS_HOST=linux;;
    *)
        OUTPUT_DIR=/cygdrive/d/build/IP_HELPER
        NDS_TARGETS_liba="SAM_BCM_MIPS4K_LNUX_DARWIN_02"
        NDS_TARGETS_lib="PHI_STM_ST20_OS20_GNS_01 NDS_INTEL_X86_WIN_STBS_01"
        NDS_HOST=win32;;
esac
NDS_VIEW_NAME=`cleartool pwv|grep "Working directory view: "|cut -f 2 -d ':'|cut -f 2 -d ' '`
OUTPUT_DIR=${OUTPUT_DIR}/${NDS_VIEW_NAME}

for NDS_PLATFORM in ${NDS_TARGETS_liba}
do
    for NDS_BUILD_TYPE in debug release
    do
        sh make_deliver.sh ${NDS_PLATFORM} ${NDS_BUILD_TYPE} ${OUTPUT_DIR} libnetwork_helper_api.a
    done
done
for NDS_PLATFORM in ${NDS_TARGETS_lib}
do
    for NDS_BUILD_TYPE in debug release
    do
        sh make_deliver.sh ${NDS_PLATFORM} ${NDS_BUILD_TYPE} ${OUTPUT_DIR} network_helper_api.lib
    done
done
(cd ../lib &&
 for file in `cleartool lsco -short -cview -r`
 do
     cleartool ci -nc ${file};
 done)
echo "Update complete of all library binaries compiled on ${NDS_HOST}"
