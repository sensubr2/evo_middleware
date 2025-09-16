##  File: compile_mor_cunit.sh
##	Description: Build xtvfs_process for the MOR environment.
##    Requires first parameter: build type = release | debug | release_dbg
##    Requires second parameter: platform type.  Example: vtppb1
##	  For additional optional parameters see Usage explanation below.
##
echo COMMAND=$0 $1 $2 $3 $4 $5 $6 $7
ERR=0
SDA=1
DISK4K=1
CLEAN=
BIG=
INIT=0
DEST_EXIST=0
DEST=
TWO_DISKS=0
DISK3TB=0
PLATFORM=$2

if [ $# -gt 8 ]
	then
		ERR=1
fi
if [ $# -le 1 ]
	then
		ERR=1
fi

case "$1" in
    debug)
	   BUILD_TYPE=debug
	   ;;
    release)
	   BUILD_TYPE=release
	   ;;
    release_dbg)
	   BUILD_TYPE=release_dbg
	   ;;
    *)
		ERR=1
esac

#Shift the type and the platform
shift 2

while (( "$#" )); do
	case "$1" in
		hda)
			SDA=0
		   ;;
		d512)
			DISK4K=0
		   ;;
		clean)
			CLEAN=clean
		   ;;
		2disks)
			TWO_DISKS=1
		   ;;
		3TB)
			DISK3TB=1
		   ;;
		   unsafe)
		        UNSAFE=1
		   ;;
	    BE)
			BIG=" PLATFORM_ENDIAN=BIG"
	    ;;
		init)
			INIT=1
		   ;;
		*)
		if [ x$DEST = "x" ]
		then
			DEST=$1
			DEST_EXIST=1
		else
			echo "ERR: 1=$1"
			ERR=1
		fi
	esac
	shift 1
done

echo "BUILD_TYPE=$BUILD_TYPE, PLATFORM=$PLATFORM, SDA=$SDA, DISK4K=$DISK4K, CLEAN=$CLEAN, TWO_DISKS=$TWO_DISKS, BIG=$BIG, DEST=$DEST, DEST_EXIST=$DEST_EXIST, ERR=$ERR, INIT=$INIT "


if [ $ERR -eq 1 ]
then
	echo
	echo
	echo Usage: "$0 <Build_type> <Platform> [clean | [ [hda] [BE] [d512] [3TB] [2disks] [destination] [init] ] ] "
	echo "<Build_type> = debug | release | release_dbg. Build_type must be the first parameter."
	echo "<Platform> = build platform, i.e. vtppb1. Platform must be the second parameter."
	echo "clean: adding clean will clean previous build"
	echo "Features: Support 4k:512 drive, /dev/sda:/dev/hda"
	echo "Default features: 4k, /dev/sda"
	echo "hda: build for /dev/had"
	echo "d512: Do not support 4k drive"
	echo "3TB: Add > 2 TB disks support"
	echo "BE: big endian compilation"
	echo "2disks: compile with 2 disks support (XTVSER_FEATURE_HDD_EXTENDER)"
	echo "usafe: unsafe remove feature.(Using XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT  definitions) "
	echo "Destination: copy xtvfs_process to sub-folder destination in //homenet/mnt/ms/stb_storage/7401_fs/build/"
	echo "init: adding init at end will cause copy of groups and suites to destination"
	echo Examples:
	echo	$0 debug vtppb1
	echo	$0 release gtpkb1 BE
	echo	$0 debug vtppb1 clean
	echo	$0 debug vtppb1 hda
	echo	$0 debug vtppb1 hda d512
	echo	$0 debug vtppb1 BE hda d512
	echo	$0 debug vtppb1 dshavit
	echo	$0 debug vtppb1 dshavit init
	echo	$0 debug vtppb1 2disks
	echo
	echo
	exit 1
fi
MOREARGS=

if [ $DISK4K -eq 1 ]
then
	MOREARGS+=" NDS_DEFINES+=XTVSER_FEATURE_SUPPORT_4K_DRIVE "
fi

if [ $SDA -eq 1 ]
then
	MOREARGS+=" NDS_DEFINES+=XTVSER_CONFIG_INTERNAL_DRIVE_DEVICE_NAME"
fi

if [ $DISK3TB -eq 1 ]
then
	MOREARGS+=" NDS_DEFINES+=XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB"
fi


if [ x$TWO_DISKS = "x1" ]
then
	MOREARGS+=" NDS_DEFINES+=XTVSER_FEATURE_HDD_EXTENDER"
fi

if [ x$UNSAFE = "x1" ]
then
	MOREARGS+=" NDS_DEFINES+=XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT"
fi

MOREARGS+=$BIG


cd ../../MHC_BUILD/MHC_BuildTree


echo "./make_mor_cunit $BUILD_TYPE $PLATFORM $CLEAN xtvfs PDL=on CDI_ISSUE_10_SUPPORT=false NDS_DEFINES=XDEBUG_STANDALONE NDS_DEFINES+=GMS_IN_COMPONENT_MODE DT=_d2s_only  NDS_DEFINES+=XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH NDS_DEFINES+=XTVSER_FEATURE_XTVFS_TEST_SUPPORT $MOREARGS"
./make_mor_cunit $BUILD_TYPE $PLATFORM $CLEAN xtvfs PDL=on CDI_ISSUE_10_SUPPORT=false NDS_DEFINES=XDEBUG_STANDALONE NDS_DEFINES+=GMS_IN_COMPONENT_MODE DT=_d2s_only  NDS_DEFINES+=XTVSER_CONFIG_XTVFS_SMART_ATA_PASS_THROUGH NDS_DEFINES+=XTVSER_FEATURE_XTVFS_TEST_SUPPORT $MOREARGS

if [ $? != 0 ]
then
	echo "!!!!!!!!!!!!!!!  Cunit compilation failed, abort  !!!!!!!!!!!!!!!"
	exit 1
fi

if [ x$CLEAN = "xclean" ]
then
	exit
fi

echo "----------- Compile xtvfs cunit succeded ------------------"

targ="/mnt/ms/stb_storage/7401_fs/build/$DEST"
build="../../MHC_BUILD/MHC_BuildTree/build/$PLATFORM/epg/$BUILD_TYPE"
src=../../MHC_BUILD/MHC_BuildTree/components/xtv/xtvser/xtvfs
cunit=../../MHC_BUILD/MHC_BuildTree/components/tools/CUnit-2.0-2

if [ $DEST_EXIST -eq 1 ]
then
	echo "----------- Copy binary file to $targ ------------------"
	echo "cp -u $build/processes/xtvfs/xtvfs_process  $targ"
	cp -u $build/processes/xtvfs/xtvfs_process  $targ
	echo "chmod 777 $targ/xtvfs_process"
	chmod 777 $targ/xtvfs_process
fi

if [ $INIT -eq 1 ]
then
	echo "----------- init on: copy cunit files to $targ ------------------"
	mkdir -p $targ/groups
	mkdir -p $targ/suites
	chmod -R 777 $targ/groups
	chmod -R 777 $targ/suites
	cp -u $cunit/Share/CUnit-Run.* $targ
	cp -u $cunit/Share/CUnit-List.* $targ
	cp -u $src/test/cunit/groups/*.grp $targ/groups/
	cp -u $src/test/cunit/suites/*.sut $targ/suites/
	cp -u $src/test/cunit/scripts/*.* $targ/
fi


