#! /bin/sh

BUILD_TYPE=$1
TARGET=$2
PROJECT=$3
OPERATION=$4
TREE_ROOT=`cygpath -m "$NDS_ROOT"`
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/lint.sh <build-type (debug|nondebug|debug_fld)> <platform (mbot|msop3|mnop|dsnh|...)> <project (sky_plus_pvod|orchid|foxtel_pvod|skit_pvod|sky_plus_sr5)> <clean - OPTIONAL> <extra parameters>"
}
export TREE_ROOT=$TREE_ROOT
export TARGET=$TARGET
. $NDS_ROOT/tools/generic/platforms.sh

export BUILD_TYPE=$BUILD_TYPE
. $NDS_ROOT/tools/generic/build_type.sh

. $NDS_ROOT/tools/generic/k_drive_checking.sh

if [ ! -d $NDS_ROOT/projects/$PROJECT ] ; then
    echo "Unexpected Project <$PROJECT>"
	Usage
    exit 1
fi
  
#exporting the argument line in order to see if COMP is defines
export $*
echo COMP is $COMP
case "$OPERATION" in

    clean)
	   echo "CLEANING ..."
       rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$TARGET/*"$COMP"*/*
       rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$TARGET/*/"$COMP"*/*
       rm -f -R ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/"$COMP"*"$BUILD_TYPE".*  
	   if [ "$TARGET" = "mbot" ]
		then
		  rm -f -r ./$TARGET/hermes_tree/mware/nds_xtv/bcm7038/$XTV_BUILD_TYPE/"$COMP"_*"$XTV_BUILD_TYPE".*
		  rm -f -r ./$TARGET/hermes_tree/mware/nds_xtv/bcm7038/ocp/"$COMP"_*"$XTV_BUILD_TYPE".*
	   fi
       exit 0
	break ;;
    *)
		shift 3
		ARGS=$*
        echo "$ARGS BUILDING ..."

esac

NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"

make $NDS_BUILD_ROOT $NDS_PLATFORM $NDS_PLATFORM_TREE $NDS_STB $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS $PLATFORM XTV_BUILD_TYPE=$XTV_BUILD_TYPE $LOCAL_COMPONENTS $OCP_LOCATION NDS_LINT:=xml XTV_PATH=. $COMPILER NDS_CODE_ORIGIN=TI $TestTools $K_DRIVE MODE:=regular $ARGS

if [ $? -ne 0 ]
then
	echo "BUILD FAILED"
	exit 1
fi

