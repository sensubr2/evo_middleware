#!/bin/bash
cd webdriver

oippb1_compiler_dir=`pwd`/../../BLD_PACE_BCM_MIPS4K_LNUX_OI_01/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_22
oipkb1_compiler_dir=`pwd`/../../BLD_KAON_BCM_MIPS4K_LNUX_OI_02/platform_cfg/linux/compiler/brcm_gcc_x86_linux_01
vnztb1_compiler_dir=`pwd`/../../BLD_TREND_BCM_MIPS4K_LNUX_VIDEOCON_01/platform_cfg/linux/compiler/mips4k_gcc_x86_linux_26

function SetPlatformVariable
{
	IB_PLATFORM=$1
	echo "In SetPlatformVariable "${IB_PLATFORM}
	case $IB_PLATFORM in
		pc)
			export CC=gcc
			export CXX=g++
			export LINK=g++
			;;
		oippb1)
			export CC=${oippb1_compiler_dir}/bin/mipsel-linux-uclibc-gcc
			export CXX=${oippb1_compiler_dir}/bin/mipsel-linux-uclibc-g++
			export LINK=${oippb1_compiler_dir}/bin/mipsel-linux-uclibc-g++
			;;
		oipkb1)
			export CC=${oipkb1_compiler_dir}/bin/mipsel-linux-uclibc-gcc
			export CXX=${oipkb1_compiler_dir}/bin/mipsel-linux-uclibc-g++
			export LINK=${oipkb1_compiler_dir}/bin/mipsel-linux-uclibc-g++
			;;
		vnztb1)
			export CC=${vnztb1_compiler_dir}/bin/mipsel-linux-uclibc-gcc
			export CXX=${vnztb1_compiler_dir}/bin/mipsel-linux-uclibc-g++
			export LINK=${vnztb1_compiler_dir}/bin/mipsel-linux-uclibc-g++
	esac
}

TARGET_LIST=$1
MODE_LIST=$2
OUTDIR=$3

if [ -z "$TARGET_LIST" ]
then
	echo "TARGET = pc"
	TARGET_LIST="pc"
fi

if [ "$TARGET_LIST" = "all" ]
then
	echo "TARGET = all"
	TARGET_LIST="pc oippb1 oipkb1 vnztb1"
fi

if [ -z "$MODE_LIST" ]
then
	echo "MODE = release release_dbg"
	MODE_LIST="release release_dbg"
fi

if [ -z "$OUTDIR" ]
then
	OUTDIR=`pwd`
fi

SUPPORTED_TARGETS="pc,oippb1,oipkb1,vnztb1"
SUPPORTED_MODES="release,release_dbg"

export PATH=/auto/spvss-evo-bin1/Published/code/utils/gyp/1.0.0:/usr/cisco/bin:/router/bin:$PATH

if [ ! -d wd ] ; then
	git clone http://stash.fr.nds.com/scm/glc/wd.git
	cd wd
	git checkout WD_1.0.0
	cd ..
fi

for TmpTarget in $TARGET_LIST
do	
	targets=($(echo $SUPPORTED_TARGETS | sed 's/,/\n/g' | grep -x $TmpTarget))
	if [ ! $targets ]
	then
		echo "Target \"$TmpTarget\" is not supported."
		exit -1;
	fi
	for TmpMode in $MODE_LIST
	do	
		modes=($(echo $SUPPORTED_MODES | sed 's/,/\n/g' | grep -x $TmpMode))
		if [ ! $modes ]
		then
			echo "Mode \"$TmpMode\" is not supported."
			exit -1;
		fi
		echo -e "\n************************************************"
		echo "Building" ${TmpTarget} ${TmpMode}
		echo "*************************************************"
		SetPlatformVariable $TmpTarget
		rm -f wd/wd.gypi
		cp targets/${TmpTarget}/wd.gypi wd/wd.gypi
		if [ ! -f wd/wd.gypi ]
		then
			echo "Create default wd.gypi"
			cp wd/wd.gypi.common wd/wd.gypi
		fi
		cp wd_common.gypi wd/wd_common.gypi
		cd wd
		./build.sh $OUTDIR ${TmpTarget} ${TmpMode}
	done
done

