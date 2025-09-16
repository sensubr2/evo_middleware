#! /bin/sh
BUILD_TYPE=$1
LRT_COMP_GROUP=.
TARGET=$2
LRT_COMP=$3
PROJECT=$4
OPERATION=$5
TREE_ROOT=`cygpath -m "$NDS_ROOT"`
CCFLAGS=
export LABRAT=TRUE
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/labrat.sh <build-type (debug|nondebug|debug_fld)> <platform (nsnp|nwnp)>  <LRT_COMP (rcm|mdi|ctm_ft|pvr)> <project (sky_plus_pvod|orchid|foxtel_pvod|skit_pvod|pdl|sky_plus_sr5)> <clean - OPTIONAL> <extra parameters>"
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
  
. $NDS_ROOT/$TARGET/$NDS/xtvser/$LRT_COMP/test/labrat/ccflags
. $NDS_ROOT/$TARGET/$NDS/xtvser/$LRT_COMP/test/labrat/labrat_config.sh

touch $NDS_ROOT/tools/generic/build_options.mk


  #exporting the argument line in order to see if COMP is defines
export $*
echo COMP is $COMP

case "$OPERATION" in

    clean)
       echo "CLEANING ..."
       rm -f -R $BUILD_OUTPUT_ROOT/*/"$COMP"*/*
	   find $NDS_ROOT/$TARGET/$NDS -name """*.idb""" -or -name """*.pdb""" | xargs rm -f 
       exit 0
  break ;;
    *)
       shift 4
		ARGS=$*
        echo "$ARGS BUILDING ..."
esac
NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$BUILD_OUTPUT_ROOT"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"
make $NDS_BUILD_ROOT $NDS_PLATFORM $NDS_PLATFORM_TREE $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS XTV_BUILD_TYPE=$XTV_BUILD_TYPE XTV_PATH=. $COMPILER ARGSLRT_TARGET_ENDIANISEM:=little_endian LRT_COMP_GROUP:=$LRT_COMP_GROUP LRT_COMP:=$LRT_COMP LRT_SUB_COMP:=$LRT_SUB_COMP $LABRAT_PORTING CCFLAGS:="${CCFLAGS}" LABRAT=TRUE MODE:=labrat
 
if [ $? -ne 0 ]
then
 echo "BUILD FAILED"
 exit 1
fi


