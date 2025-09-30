#!/bin/sh
#TODO add parameters clean,1..10,menu/--help (default build all)

case `uname` in
    Linux)
        BUILD_DIR=`pwd`/build_out
        mkdir -p ${BUILD_DIR}
        HOST=linux
        ;;
    *)
        BUILD_DIR=c:/fusion/usb_helper_build
        HOST=win32
        ;;
esac

START_TIME=`date +%Y%m%d%H%M%S`

if [ ${HOST} = "linux" ]; then
	PLATFORM='NDS_INTEL_X86_NATIVE SAM_BCM_MIPS4K_LNUX_DARWIN_02'
#	SAM_BCM_MIPS4K_LNUX_DARWIN_02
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
    for type in release debug
	do
		case ${platform} in
			SAM_BCM_MIPS4K_LNUX_DARWIN_02) endian_options='BigEndian LittleEndian';;
			*) endian_options='none';;
		esac

		for endian in ${endian_options}
		do
			make_call="make NDS_PLATFORM=${platform} NDS_BUILD_ROOT=${BUILD_DIR} NDS_PROJECT=fusion2_usb_helper NDS_BUILD_TYPE=${type} NDS_BUILD_TYPE_usb_helper=${type} FUSION_PROFILE_OPTIONS=HOTPLUG"
			if [[ ${endian} == "none" ]]; then
				make_call="${make_call} $* 2>&1 | tee ${BUILD_DIR}/${platform}_${type}.txt";
			else
				make_call="${make_call} NDS_PLATFORM_ENDIAN:=${endian} $* 2>&1 | tee ${BUILD_DIR}/${platform}_${endian}_${type}.txt";
			fi

			#enable this for formatting the output for VS
			#|sed -r 's/^.*\/([a-zA-Z0-9_]+\.[ch]):([0-9]+): ([ew])/\1\(\2\) : \3/' \
			#|sed -r 's/^([a-zA-Z0-9_]+\.[ch]):([0-9]+): ([ew])/\1\(\2\) : \3/' \
			#|grep -v "defined but not used" \
			#|grep -e error -e warning -e "MAKE COMPLETED"

			echo ""
			echo "************"
			echo "** ${make_call}"
			echo "************"			

			eval ${make_call}        
		done
    done
done

#optionaly copy the libs:
#        case ${platform} in
#            "PHI_STM_ST20_OS20_GNS_01" | "SAM_STM_ST20_OS20_GNS_01")
#                cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/usb_helper.lib ../lib/${platform}/${HOST}/${type}/
#                echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/usb_helper.lib ../lib/${platform}/${HOST}/${type}/"
#                ;;
#            "NDS_INTEL_X86_WIN_STBS_01")
#                if [ ${HOST} = "win32" ]; then
#                    cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/usb_helper.lib ../lib/${platform}/${HOST}/${type}/
#                    echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/usb_helper.lib ../lib/${platform}/${HOST}/${type}/"
#                else
#                    cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/libusb_helper.a ../lib/${platform}/${HOST}/${type}/
#                    echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/libusb_helper.a ../lib/${platform}/${HOST}/${type}/"
#                fi
#                ;;
#            *)
#                cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/libusb_helper.a ../lib/${platform}/${HOST}/${type}/
#                echo "cp ${BUILD_DIR}/${platform}/components/helper_libraries/usb_helper/lib/${type}/libusb_helper.a ../lib/${platform}/${HOST}/${type}/"
#                ;;
#        esac
