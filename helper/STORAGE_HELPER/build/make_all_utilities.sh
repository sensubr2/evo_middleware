#!/bin/sh

BUILD_DIR=`pwd`

case `uname` in
    Linux)
        BUILD_DIR=`pwd`
        HOST=linux
        ;;
    *)
        BUILD_DIR=d:/tmp/build/storage_helper
        HOST=win32
        ;;
esac

START_TIME=`date +%Y%m%d%H%M%S`
#for file in NDS_INTEL_X86_NATIVE NDS_INTEL_X86_WIN_STBS_01 PACE_BCM_MIPS4K_LNUX_PRHD_01 NDS_INTEL_X86_WIN_STBS_02 NDS_INTEL_X86_LNUX_FLIP_01 PHI_STM_ST20_OS20_GNS_01 SAM_STM_ST20_OS20_GNS_01 BCM_BCM_MIPS4K_LNUX_97401CX_01 TMM_BCM_MIPS4K_LNUX_DARWIN_01 SAM_BCM_MIPS4K_LNUX_DARWIN_02 PACE_BCM_MIPS4K_LNUX_GPVR_01 PACE_BCM_MIPS4K_LNUX_DARWIN_01 BCM_BCM_MIPS4K_LNUX_97325_01 AMS_NXP_ARM9_LNUX_DARWIN_01 AMS_BCM_MIPS4K_LNUX_DARWIN_01 SAM_BCM_MIPS4K_LNUX_DARWIN_03 PACE_BCM_MIPS4K_LNUX_GPVR_02 TMM_BCM_MIPS4K_LNUX_DARWIN_02 PACE_BCM_MIPS4K_LNUX_DARWIN_02 AMS_NXP_ARM9_LNUX_DARWIN_03 PACE_BCM_MIPS4K_LNUX_F2_01 PACE_BCM_MIPS4K_LNUX_F2_02

if [ ${HOST} = "linux" ]; then
    PLATFORM='NDS_INTEL_X86_NATIVE
            NDS_INTEL_X86_WIN_STBS_01
            NDS_INTEL_X86_WIN_STBS_02
            NDS_INTEL_X86_LNUX_FLIP_01
            PHI_STM_ST20_OS20_GNS_01
            BCM_BCM_MIPS4K_LNUX_97325_01
            SAM_STM_ST20_OS20_GNS_01
            STM_STM_ST40_LNUX_MB422_01
            STM_STM_ST40_LNUX_HDREF_02
            BCM_BCM_MIPS4K_LNUX_97401CX_01'
else
    PLATFORM='NDS_INTEL_X86_NATIVE
            NDS_INTEL_X86_WIN_STBS_01
            NDS_INTEL_X86_WIN_STBS_02
            NDS_INTEL_X86_LNUX_FLIP_01
            PHI_STM_ST20_OS20_GNS_01
            BCM_BCM_MIPS4K_LNUX_97325_01
            SAM_STM_ST20_OS20_GNS_01
            STM_STM_ST40_LNUX_MB422_01
            STM_STM_ST40_LNUX_HDREF_02
            BCM_BCM_MIPS4K_LNUX_97401CX_01'
fi

for file in ${PLATFORM}
do
    for type in debug release
    do
        echo ""
        echo "************"
        echo "**  make_${file} NDS_BUILD_TYPE_storage_utilities=${type}  NDS_BUILD_TYPE=${type}"
        echo "************"
        sh make_${file} NDS_PROJECT=fusion2_storage_utilities NDS_BUILD_TYPE=${type} NDS_BUILD_TYPE_storage_utilities=${type} $* 2>&1 | tee ${file}_${START_TIME}_${HOST}_${type}.txt
    done
done


if [ ${HOST} = "linux" ]; then
    ENDIAN_PLATFORM='PACE_BCM_MIPS4K_LNUX_PRHD_01
            AMS_NXP_ARM9_LNUX_DARWIN_01
            AMS_NXP_ARM9_LNUX_DARWIN_03
            SAM_BCM_MIPS4K_LNUX_DARWIN_02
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
else
    ENDIAN_PLATFORM='PACE_BCM_MIPS4K_LNUX_PRHD_01
            AMS_NXP_ARM9_LNUX_DARWIN_01
            AMS_NXP_ARM9_LNUX_DARWIN_03
            SAM_BCM_MIPS4K_LNUX_DARWIN_02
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
fi

for endianfile in ${ENDIAN_PLATFORM}
do
	for endiantype in debug release
	do
		for endian in LittleEndian BigEndian
		do
			echo ""
			echo "************"
			echo "**  make_${endianfile} NDS_BUILD_TYPE_storage_utilities=${endiantype}  NDS_BUILD_TYPE=${endiantype} NDS_PLATFORM_ENDIAN=${endian}"
			echo "************"
			sh make_${endianfile} NDS_PROJECT=fusion2_storage_utilities NDS_BUILD_TYPE=${endiantype} NDS_BUILD_TYPE_storage_utilities=${endiantype} NDS_PLATFORM_ENDIAN=${endian} $* 2>&1 | tee ${endianfile}_${START_TIME}_${HOST}_${endiantype}_${endian}.txt
		done
	done
done


