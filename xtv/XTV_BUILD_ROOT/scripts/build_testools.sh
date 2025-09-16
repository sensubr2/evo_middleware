#! /bin/sh

BUILD_TYPE=$1
TARGET=$2
PROJECT=$3
TOOL_TYPE=$4
OPERATION=$5
LOCAL_COMPONENTS=
TREE_ROOT=`cygpath -m "$NDS_ROOT"`
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/build_testools.sh <build-type (debug|nondebug|debug_fld)> <platform (mbot)> <project (sky_plus_pvod|orchid|foxtel_pvod|skit_pvod|sky_plus_sr5|pr6|pr7)> <tool type (xapp_bridge|xapp|dsim|xdebug_osd|dbt|pdm_simulation|oth)> <clean - OPTIONAL> <extra parameters>"
}
export TREE_ROOT=$TREE_ROOT
export TARGET=$TARGET
. $NDS_ROOT/tools/generic/platforms.sh

export BUILD_TYPE=$BUILD_TYPE
. $NDS_ROOT/tools/generic/build_type.sh

. $NDS_ROOT/tools/generic/k_drive_checking.sh


CCFLAGS=
if [ -f $NDS_ROOT/$TARGET/$NDS/xtvser/xtv_main/ccflags -a "$TARGET"="nwnp" ] ; then
    echo "Reading $NDS_ROOT/$TARGET/$NDS/xtvser/xtv_main/ccflags"
. $NDS_ROOT/$TARGET/$NDS/xtvser/xtv_main/ccflags
fi
 
if [ ! -d $NDS_ROOT/projects/$PROJECT ] ; then
    echo "Unexpected Project <$PROJECT>"
	Usage
    exit 1
  fi
case "$TOOL_TYPE" in
    xapp_bridge)
	echo "TestTools type is xapp_bridge "
	TestTools="TestTools:=xapp_bridge XRPC:= XDBT:="
	break ;;
    xapp)
    echo "TestTools type is xapp "
	TestTools="TestTools:=xapp XRPC:=_xrpc XDBT:="
	break ;;
	dsim)
    echo "TestTools type is dsim "
	TestTools="TestTools:=dsim XRPC:=_xrpc XDBT:="
	break ;;
	xdebug_osd)
    echo "TestTools type is xdebug_osd "
	TestTools="TestTools:=xdebug_osd XRPC:=_xrpc XDBT:="
	break ;;
	dbt)
    echo "TestTools type is dbt_tool "
	TestTools="TestTools:=dbt XDBTool:=_dbt"
	break ;;
	pdm_simulation)
    echo "TestTools type is pdm_simulation "
	TestTools="TestTools:=pdm_simulation XRPC:= XDBT:="
	break ;;
	oth)
    echo "TestTools type is oth "
	TestTools="TestTools:=oth XRPC:= XDBT:="
	break ;;
    *)
        echo "Unexpected TestTools type <$TOOL_TYPE>"
        echo "Supported TestTools types: <xapp_bridge|xapp|dsim|xdebug_osd|dbt>"
	Usage
        exit 1
esac

#exporting the argument line in order to see if COMP is defines
export $*
echo COMP is $COMP

SPECIAL_TYPE=tools
mkdir -p ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE
mkdir -p ./$TARGET/hermes_tree/mware/nds_xtv/bcm7038/$XTV_BUILD_TYPE/$SPECIAL_TYPE

case "$OPERATION" in

    clean)
	   echo "CLEANING ..."
	   echo "Removing $SPECIAL_TYPE libraries"
       rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*"$COMP"*/*
       rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*/"$COMP"*/*
       rm -f -R ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE/"$COMP"*"$BUILD_TYPE".*  
	   if [ "$TARGET" = "mbot" ]
		then
		  rm -f -r ./$TARGET/hermes_tree/mware/nds_xtv/bcm7038/$XTV_BUILD_TYPE/$SPECIAL_TYPE/"COMP"_*"$XTV_BUILD_TYPE".*
	   fi
       exit 0
	break ;;
    *)
		shift 4
		ARGS=$*
        echo "$ARGS BUILDING ..."

esac

cd $NDS_ROOT

NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"
OTV_FULL_PATH="OTV_FULL_PATH:=$TREE_ROOT/$TARGET/$OTV_PATH"

make $NDS_BUILD_ROOT $NDS_PLATFORM $NDS_PLATFORM_TREE $NDS_STB $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS $PLATFORM XTV_BUILD_TYPE=$XTV_BUILD_TYPE $LOCAL_COMPONENTS $OCP_LOCATION SPECIAL_TYPE=$SPECIAL_TYPE XTV_PATH=. $COMPILER $TestTools $K_DRIVE MODE:=regular $ARGS $OTV_FULL_PATH

if [ $? -ne 0 ]
then
	echo "BUILD FAILED"
	exit 1
fi
