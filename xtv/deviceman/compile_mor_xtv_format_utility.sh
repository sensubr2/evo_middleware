echo COMMAND=$0 $1 $2 $3 $4 $5
TARGET=$2
ERR=0
BIG=
DEST_NUM=0
DEST=
XTVFS_VER_FILE_PATH=.../evo_middleware/xtv/xtvfs/src
XTVFS_VER_FILE=xtvfs_ver.c

if [ $# -eq 4 ]
	then
	case "$4" in
		clean)
			CLEAN=clean_app
	   break ;;
	   BE)
			BIG="PLATFORM_ENDIAN=BIG"
	   break ;;
		init)
				ERR=1
		   ;;
		*)
			DEST=$4
			DEST_NUM=1 
	esac
fi

if [ $# -eq 5 ]
then
	if [ $DEST_NUM -eq 0 ]
	then
		DEST=$5
		DEST_NUM=1 
	fi
fi


TOOL_NAME=xtv_format_utility
COMPONENTS_TO_BUILD=$(pwd)/tools/src
XDEVMAN_TOOL_DEST=$COMPONENTS_TO_BUILD
PROJ_CONFIG_PATH=../evo_build/projects/$TOOL_NAME
COMPILE_DEP_FILE_PATH=$COMPONENTS_TO_BUILD/../
XTVFS_DEP_FILE_PATH=../evo_middleware/xtv/xtvfs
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

if [ $ERR -eq 1 ]
then
	echo
	echo
	echo Usage: "$0 <Build_type> <Platform> [clean | BE] [destination]"
	echo "<Build_type> = debug | release | release_dbg"
	echo "<Platform> = build platform, i.e. vtppb1"
	echo "Adding clean will clean previous build"
	echo "Adding BE will set big endian compilation"
	echo "Destination: copy xtvfs_process to sub-folder destination in //homenet/mnt/ms/stb_storage/7401_fs/build/"
	echo Examples:
	echo	$0 debug vtppb1
	echo	$0 release gtpkb1 BE
	echo	$0 release_dbg vtppb1 clean
	echo	$0 debug vtppb1 szak
	echo	$0 release gtpkb1 BE dshavit
	exit 1
fi

function docleanup
{
	rm -rf $PROJ_CONFIG_PATH/
	rm -rf $XDEVMAN_TOOL_DEST/tmp/
	rm -rf $COMPONENTS_TO_BUILD/../../../evo_middleware/helper/STORAGE_HELPER/inc/nds/common.h
	rm -rf $COMPONENTS_TO_BUILD/../../../evo_middleware/helper/STORAGE_HELPER/inc/nds/cdi_stdint.h
}

ARGS="NDS_DEFINES+=XTVSER_FEATURE_SUPPORT_4K_DRIVE NDS_PROJECT=xtv_format_utility PLATFORM=lnx $BIG"

cd ../build_system
rm -rf $PROJ_CONFIG_PATH/
rm -rf $XDEVMAN_TOOL_DEST/tmp/
mkdir $XDEVMAN_TOOL_DEST/tmp
mkdir $PROJ_CONFIG_PATH
cp -f $COMPILE_DEP_FILE_PATH/*.mk $PROJ_CONFIG_PATH/.
cp -f $COMPILE_DEP_FILE_PATH/makefile $PROJ_CONFIG_PATH/.
cp -f $XTVFS_VER_FILE_PATH/$XTVFS_VER_FILE $XDEVMAN_TOOL_DEST/tmp
cp -f $XTVFS_DEP_FILE_PATH/platform/src/xdatstubs.c $XDEVMAN_TOOL_DEST/tmp/
cp -f $XTVFS_DEP_FILE_PATH/platform/lnx/src/*.c $XDEVMAN_TOOL_DEST/tmp/
cp -f $XTVFS_DEP_FILE_PATH/infrastructure/src/*.c $XDEVMAN_TOOL_DEST/tmp/
cp -f $COMPONENTS_TO_BUILD/../../../evo_middleware/HAL/CDI/include/common.h $COMPONENTS_TO_BUILD/../../../evo_middleware/helper/STORAGE_HELPER/inc/nds/
cp -f $COMPONENTS_TO_BUILD/../../../evo_middleware/HAL/CDI/include/cdi_stdint.h $COMPONENTS_TO_BUILD/../../../evo_middleware/helper/STORAGE_HELPER/inc/nds/
export TARGET=$TARGET
TARGET_SH=$(find $(pwd)/../evo_build/projects -name $TARGET -type d -print -quit -follow)
cp -f $TARGET_SH/defines.mk $PROJ_CONFIG_PATH/
# The script will create results in: view>/MHC_BUILD/MHC_BuildTree/build/<platform>/TOOL_NAME
# the second $COMPONENTS_TO_BUILD is needed in order for the MOR make system not to create the epg folder under <view>/MHC_BUILD/MHC_BuildTree/build/<platform>/
export APP=$TOOL_NAME
./make_mor $BUILD_TYPE $TARGET $CLEAN $ARGS CUNIT=FALSE BUILD_SYSTEM=MOR COMPONENTS_TO_BUILD=$COMPONENTS_TO_BUILD $COMPONENTS_TO_BUILD APP=$TOOL_NAME NDS_USE_PARALLEL_BUILD=NO MAKE=/usr/bin/make


 if [ $? != 0 ]
 then
	echo "!!!!!!!!!!!!!!!  $TOOL_NAME compilation failed  !!!!!!!!!!!!!!!"
	docleanup
	exit 1
 fi

if [ $CLEAN ]
then
	echo "----------- Cleaning $TARGET succeded ------------------"
else
 echo "----------- Compile $TOOL_NAME succeded ------------------"
 docleanup	
 rm -f ../evo_build/projects/$TOOL_NAME/defines.mk
 rm -rf $XDEVMAN_TOOL_DEST/tmp/
 targ="/mnt/ms/stb_storage/7401_fs/build/$DEST"
 build_fmt="../../build/$2/$TOOL_NAME/$BUILD_TYPE/xtv_format_utility" 
 rm -rf $build_fmt/tmp/ 
 echo " results in: $build_fmt/$TOOL_NAME"
 if [ $DEST_NUM -eq 1 ]
 then
	echo "----------- Copy binary file to $targ ------------------"
	cp -u $build_fmt/$TOOL_NAME  $targ
	chmod 777 $targ/$TOOL_NAME
 fi
fi
