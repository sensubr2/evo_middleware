#!/bin/sh

case `uname` in
    Linux)
        RM_DIR=/vobs/FUSIONOS/STORAGE_HELPER/build
        HOST=linux
        ;;
    *)
        RM_DIR=/cygdrive/d/tmp/build/storage_helper
        HOST=win32
        ;;
esac

if [ ${HOST} = "linux" ]; then
    PLATFORM='NDS_INTEL_X86_NATIVE
            NDS_INTEL_X86_WIN_STBS_01
            PACE_BCM_MIPS4K_LNUX_PRHD_01 
            BCM_BCM_MIPS4K_LNUX_97325_01
            NDS_INTEL_X86_WIN_STBS_02 
            NDS_INTEL_X86_LNUX_FLIP_01 
            PHI_STM_ST20_OS20_GNS_01
            SAM_STM_ST20_OS20_GNS_01
            BCM_BCM_MIPS4K_LNUX_97401CX_01
            SAM_BCM_MIPS4K_LNUX_DARWIN_02
            STM_STM_ST40_LNUX_MB422_01
            AMS_NXP_ARM9_LNUX_DARWIN_01
            AMS_NXP_ARM9_LNUX_DARWIN_03
            STM_STM_ST40_LNUX_HDREF_02
            PACE_BCM_MIPS4K_LNUX_GPVR_01
            PACE_BCM_MIPS4K_LNUX_DARWIN_01
            PACE_BCM_MIPS4K_LNUX_F2_01
            PACE_BCM_MIPS4K_LNUX_F2_02
            TMM_BCM_MIPS4K_LNUX_DARWIN_01
            TMM_BCM_MIPS4K_LNUX_DARWIN_02
            AMS_BCM_MIPS4K_LNUX_DARWIN_01
            SAM_BCM_MIPS4K_LNUX_DARWIN_03
            PACE_BCM_MIPS4K_LNUX_GPVR_02
            PACE_BCM_MIPS4K_LNUX_DARWIN_02'
for file in ${PLATFORM}
do
    rm ${RM_DIR}/${file} -rf
done
else
    rm ${RM_DIR} -rf
fi

