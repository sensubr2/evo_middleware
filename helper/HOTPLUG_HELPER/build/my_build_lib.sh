#!/bin/sh
#TODO add parameters clean,1..10,menu/--help (default build all)

case `uname` in
    Linux)
        BUILD_DIR=`pwd`/build_out
        mkdir -p ${BUILD_DIR}
        HOST=linux
        ;;
    *)
        BUILD_DIR=c:/fusion/hotplug_helper_build
        HOST=win32
        ;;
esac

START_TIME=`date +%Y%m%d%H%M%S`

if [ ${HOST} = "linux" ]; then
	PLATFORM='PACE_BCM_MIPS4K_LNUX_GPVR_01'
#        'SAM_BCM_MIPS4K_LNUX_DARWIN_02'
#	NDS_INTEL_X86_NATIVE
#	NDS_INTEL_X86_WIN_STBS_01
#	NDS_INTEL_X86_WIN_STBS_02
#	NDS_INTEL_X86_LNUX_FLIP_01
#	PHI_STM_ST20_OS20_GNS_01
#	PACE_BCM_MIPS4K_LNUX_PRHD_01
#	BCM_BCM_MIPS4K_LNUX_97325_01
#	SAM_STM_ST20_OS20_GNS_01
#	STM_STM_ST40_LNUX_MB422_01
#	STM_STM_ST40_LNUX_HDREF_02
#	BCM_BCM_MIPS4K_LNUX_97401CX_01
#	AMS_NXP_ARM9_LNUX_DARWIN_01
#	PACE_BCM_MIPS4K_LNUX_GPVR_01

else
	PLATFORM='SAM_BCM_MIPS4K_LNUX_DARWIN_02'
#	NDS_INTEL_X86_WIN_STBS_01
#	NDS_INTEL_X86_WIN_STBS_02
#	NDS_INTEL_X86_LNUX_FLIP_01
#	PHI_STM_ST20_OS20_GNS_01
#	PACE_BCM_MIPS4K_LNUX_PRHD_01
#	BCM_BCM_MIPS4K_LNUX_97325_01
#	SAM_STM_ST20_OS20_GNS_01
#	STM_STM_ST40_LNUX_MB422_01
#	STM_STM_ST40_LNUX_HDREF_02
#	BCM_BCM_MIPS4K_LNUX_97401CX_01
#	AMS_NXP_ARM9_LNUX_DARWIN_01
#	PACE_BCM_MIPS4K_LNUX_GPVR_01
fi

for platform in ${PLATFORM}
do
    for type in release
    #release TODO enable this later
    do
        echo ""
        echo "************"
        echo "**  make NDS_PLATFORM=${platform} NDS_BUILD_TYPE_hotplug_helper=${type} NDS_BUILD_TYPE=${type}"
        echo "************"
        
        #TODO remove this
        rm -rf ${BUILD_DIR}/${platform}
        
        make NDS_PLATFORM=${platform} NDS_BUILD_ROOT=${BUILD_DIR} NDS_PROJECT=fusion2_hotplug_helper NDS_BUILD_TYPE=${type} NDS_BUILD_TYPE_hotplug_helper=${type} FUSION_PROFILE_DEFINES=HOTPLUG_SUPPORT  $* 2>&1 | tee ${BUILD_DIR}/${platform}_${START_TIME}_${HOST}_${type}.txt \
			#|grep -e error -e warning -e "MAKE COMPLETED" |sed -r 's/^.*\/([a-zA-Z0-9_]+\.[ch]):([0-9]+): ([ew])/\1\(\2\) : \3/'
			#grep -v "defined but not used"

    done
done

#optionaly copy the libs:
#        case ${platform} in
#            "PHI_STM_ST20_OS20_GNS_01" | "SAM_STM_ST20_OS20_GNS_01")
#                cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/hotplug_helper.lib ../lib/${platform}/${HOST}/${type}/
#                echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/hotplug_helper.lib ../lib/${platform}/${HOST}/${type}/"
#                ;;
#            "NDS_INTEL_X86_WIN_STBS_01")
#                if [ ${HOST} = "win32" ]; then
#                    cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/hotplug_helper.lib ../lib/${platform}/${HOST}/${type}/
#                    echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/hotplug_helper.lib ../lib/${platform}/${HOST}/${type}/"
#                else
#                    cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/libhotplug_helper.a ../lib/${platform}/${HOST}/${type}/
#                    echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/libhotplug_helper.a ../lib/${platform}/${HOST}/${type}/"
#                fi
#                ;;
#            *)
#                cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/libhotplug_helper.a ../lib/${platform}/${HOST}/${type}/
#                echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/hotplug_helper/lib/${type}/libhotplug_helper.a ../lib/${platform}/${HOST}/${type}/"
#                ;;
#        esac
