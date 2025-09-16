##  File: compile_mor_xtvfs_tools.sh
##	Description: Build either xtvfs_format or xtvfs_utils for the MOR environment.
##	  Example Usage: compile_mor_xtvfs_tools.sh format release vtppb1
##	  Requires 3 parameters: <tool type = format | utils> <build type = release | debug | release_dbg>
##    <platform type, example: vtppb1>
##	  For additional optional parameters see Usage explanation below.
##
echo " This utility is to be compiled from path <REPO-Path>/code/xtvfs "
echo COMMAND=$0 $1 $2 $3 $4 $5
TARGET=$3
ERR=0
BIG=
DEST_NUM=0
DEST=
DISK3TB=0
IS_UTIL=0

if [ $# -gt 5 ]
	then
		ERR=1
fi
if [ $# -le 2 ]
	then
		ERR=1
fi

case "$1" in
    format)
	   TOOL_NAME=xtvfs_format
       COMPONENTS_TO_BUILD=xtv/xtvser/xtvfs/XtvfsFormat/src
	   ;;
    utils)
	   TOOL_NAME=xtvfs_utils
       COMPONENTS_TO_BUILD=xtv/xtvser/xtvfs/xtvfs_utilities/src
	   IS_UTIL=1
	   ;;
    *)
		ERR=1
esac

case "$2" in
    debug)
	   BUILD_TYPE=debug
	   ;;
    release)
	   BUILD_TYPE=release
	   ;;
    release_dbg)
	   BUILD_TYPE=nondebug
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
		clean)
			CLEAN=clean
		   ;;
		3TB)
			DISK3TB=1
		   ;;
	    BE)
			BIG=" PLATFORM_ENDIAN=BIG"
	    ;;
		*)
			DEST=$1
			DEST_NUM=1 
	esac
	shift 1
done

echo "BUILD_TYPE=$BUILD_TYPE, PLATFORM=$PLATFORM, SDA=$SDA, DISK4K=$DISK4K, CLEAN=$CLEAN, BIG=$BIG, DEST=$DEST, DEST_EXIST=$DEST_EXIST, ERR=$ERR, INIT=$INIT "


if [ $DEST_NUM -eq 0 ]
then
	ERR=1 
fi



if [ $ERR -eq 1 ]
then
	echo
	echo
	echo Usage: "$0 <tool_name> <Build_type> <Platform> [clean | BE | 3TB] [destination]"
	echo "<tool_name> = format | utils "
	echo "<Build_type> = debug | release | release_dbg"
	echo "<Platform> = build platform, i.e. vtppb1"
	echo "Adding clean will clean previous build"
	echo "Adding BE will set big endian compilation"
	echo "3TB: Add > 2 TB disks support"
	echo "Destination: copy xtvfs_process to sub-folder destination in //homenet/mnt/ms/stb_storage/7401_fs/build/"
	echo Examples:
	echo	$0 format debug vtppb1
	echo	$0 format release gtpkb1 BE
	echo	$0 format release_dbg vtppb1 clean
	echo	$0 utils debug vtppb1 3TB szak
	echo	$0 utils release gtpkb1 BE dshavit
	exit 1
fi

ARGS="NDS_DEFINES+=XTVSER_FEATURE_SUPPORT_4K_DRIVE NDS_PROJECT=xtvfs_tools PLATFORM=lnx $BIG "
if [ $DISK3TB -eq 1 ]
then
	ARGS+=" NDS_DEFINES+=XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB"
fi
if [ $IS_UTIL -eq 1 ]
then
	ARGS+=" NDS_DEFINES+=XTVFS_UTILITY"
fi

cd ../build_system

# The script will craete results in: view>/MHC_BUILD/MHC_BuildTree/build/<platform>/TOOL_NAME
# the second $COMPONENTS_TO_BUILD is needed in order for the MOR make system not to create the epg folder under <view>/MHC_BUILD/MHC_BuildTree/build/<platform>/
export APP=$TOOL_NAME
./make_mor $BUILD_TYPE $TARGET $CLEAN $ARGS CUNIT=FALSE BUILD_SYSTEM=MOR COMPONENTS_TO_BUILD=$COMPONENTS_TO_BUILD $COMPONENTS_TO_BUILD APP=$TOOL_NAME NDS_USE_PARALLEL_BUILD=NO

 if [ $? != 0 ]
 then
	echo "!!!!!!!!!!!!!!!  $TOOL_NAME compilation failed  !!!!!!!!!!!!!!!"
	exit 1
 fi

if [ $CLEAN ]
then
	echo "----------- Cleaning $TARGET succeeded ------------------"
else
 echo "----------- Compile $TOOL_NAME succeeded ------------------"
 targ="/mnt/ms/stb_storage/7401_fs/build/$DEST"
 build_fmt="../../build/$TARGET/$TOOL_NAME/$BUILD_TYPE"
 echo " results in: $build_fmt/components/processes/$TOOL_NAME"
 if [ $DEST_NUM -eq 1 ]
 then
	echo "----------- Copy binary file to $targ ------------------"
	cp -u $build_fmt/components/processes/$TOOL_NAME  $targ
	chmod 777 $targ/$TOOL_NAME
 fi
fi