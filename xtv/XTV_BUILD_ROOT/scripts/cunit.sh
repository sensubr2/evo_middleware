#! /bin/sh
BUILD_TYPE=$1
TARGET=$2
LOC_COMP=$3
PROJECT=$4
OPERATION=$5
TREE_ROOT=`cygpath -m "$NDS_ROOT"`
CCFLAGS=
export CUNIT=TRUE
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/cunit.sh <build-type (debug|nondebug|debug_fld)> <platform (nsnp|nwnp)>  <LOCAL_COMP (rcm|mdi|ctm_ft|pvr|...)> <project (sky_plus_pvod|orchid|foxtel_pvod|skit_pvod|pdl|sky_plus_sr5|...)> <clean - OPTIONAL> <extra parameters>"
}
 
export TARGET=$TARGET
. $NDS_ROOT/tools/generic/platforms.sh

export BUILD_TYPE=$BUILD_TYPE
. $NDS_ROOT/tools/generic/build_type.sh


if [ ! -d $NDS_ROOT/projects/$PROJECT ] ; then
    echo "Unexpected Project <$PROJECT>"
 Usage
    exit 1
  fi
  
. $NDS_ROOT/$TARGET/$NDS/xtvser/$LOC_COMP/test/cunit/ccflags

touch $NDS_ROOT/tools/generic/build_options.mk

  #exporting the argument line in order to see if COMP is defines
export $*
echo COMP is $COMP

case "$OPERATION" in

    clean)
       echo "CLEANING ..."
       rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*
       exit 0
  break ;;
    *)
       shift 4
		ARGS=$*
        echo "$ARGS BUILDING ..."
esac
NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"
make $NDS_BUILD_ROOT $NDS_PLATFORM $NDS_PLATFORM_TREE $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS XTV_BUILD_TYPE=$XTV_BUILD_TYPE XTV_PATH=. $COMPILER LOC_COMP:=$LOC_COMP CCFLAGS:="${CCFLAGS}" CUNIT=TRUE MODE:=cunit TARGET_XTV_DEFINES_MAKEFILE= XTV_FEATURE_SETS_PATH=$TREE_ROOT/projects/feature_sets $ARGS
 
if [ $? -ne 0 ]
then
 echo "BUILD FAILED"
 exit 1
fi


