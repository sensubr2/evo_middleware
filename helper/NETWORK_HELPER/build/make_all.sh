#!/bin/sh

case `uname` in
    Linux)
#FILE_LIST="make_cunit 
#           make_NDS_INTEL_X86_NATIVE 
#           make_SAM_BCM_MIPS4K_LNUX_DARWIN_01 
#           make_SAM_BCM_MIPS4K_LNUX_DARWIN_02 
#           make_STM_STM_ST20_OS20_GNS_01 
#           make_PHI_STM_ST20_OS20_GNS_01 
#           make_SAM_STM_ST20_OS20_GNS_01 
#           make_NDS_INTEL_X86_WIN_STBS_01"
        FILE_LIST="make_SAM_BCM_MIPS4K_LNUX_DARWIN_02 
                   make_SAM_BCM_MIPS4K_LNUX_DARWIN_03
                   make_PHI_STM_ST20_OS20_GNS_01 
                   make_NDS_INTEL_X86_WIN_STBS_01 
                   make_PACE_BCM_MIPS4K_LNUX_PRHD_01 
                   make_PACE_BCM_MIPS4K_LNUX_GPVR_01 
                   make_SAM_STM_ST20_OS20_GNS_01 
                   make_NDS_INTEL_X86_WIN_STBS_02 
                   make_NDS_INTEL_X86_NATIVE"
        HOST=lnx;;
    *)
        FILE_LIST="make_PHI_STM_ST20_OS20_GNS_01 
                   make_PACE_BCM_MIPS4K_LNUX_GPVR_01 
                   make_NDS_INTEL_X86_WIN_STBS_01 
                   make_SAM_STM_ST20_OS20_GNS_01 
                   make_PACE_BCM_MIPS4K_LNUX_PRHD_01 
                   make_NDS_INTEL_X86_WIN_STBS_02"
        HOST=wnd;;
esac

START_TIME=`date +%Y%m%d%H%M%S`
for file in ${FILE_LIST}
do
    for type in debug release
    do
        sh ${file}.sh NDS_BUILD_TYPE=${type} $* 2>&1 | tee ${file}_${START_TIME}_${HOST}_${type}.txt
    done
done
