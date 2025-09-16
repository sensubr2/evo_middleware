#! /bin/sh

BUILD_TYPE=$1
TARGET=$2
OPERATION=$3
PROJECT=skit_pvod
LOCAL_COMPONENTS=
IP=

TREE_ROOT=`cygpath -m "$NDS_ROOT"`
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/build_skit_pvod.sh <build-type (debug|nondebug|debug_fld)> <platform (isop|ibop|ibop_sd|ib2op|icoa|ibos|ibos4)> <clean - OPTIONAL> <extra parameters>"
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

sh $NDS_ROOT/tools/generic/hpp_preprocess.sh $TREE_ROOT/$TARGET/$OTV_PATH/include $TREE_ROOT/$TARGET/$OTV_PATH/include opentvx $PROJECT
if [ $? -ne 0 ]
then
	echo "BUILD FAILED"
	exit 1
fi
MILS_SPECIAL=`echo $* | grep MILS`
XDAT_SPECIAL=`echo $* | grep XDAT=on`
XDEBUG_IP_SPECIAL=`echo $* | grep XDEBUG_IP=on`

if [ "$XDEBUG_IP_SPECIAL" ]
then
IP=_ip
fi

#exporting the argument line in order to see if COMP is defines
export $*
echo COMP is $COMP$IP

if [ "$MILS_SPECIAL" -a  "$XDAT_SPECIAL" ]
then
echo "cannot choose XDAT and MILESTONES"
Usage
fi

if [ "$MILS_SPECIAL" ]
then
SPECIAL_TYPE=mils
fi
if [ "$XDAT_SPECIAL" ]
then
SPECIAL_TYPE=xdat
fi

mkdir -p ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE

case "$OPERATION" in

    clean)
	   echo "CLEANING ..."
	    echo "Removing $SPECIAL_TYPE libraries"
echo "Removing $COMP$IP"...
		if [ "$IP" = "_ip" -o "$COMP" = "" ]
		then
			rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*"$COMP"*"$IP"/*	
			rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*/"$COMP"*"$IP"/*
			rm -f -R ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE/"$COMP"*"$IP"_"$BUILD_TYPE".*
	else
			find $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET -name *"$COMP"* -type d -and \! -wholename "*ip*" | xargs rm -f -R
			find $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*/*"$COMP"* -type d -and \! -wholename "*ip*" | xargs rm -f -R
			find ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE/*"$COMP"* -type f -and \! -wholename "*ip*" | xargs rm -f -R 
		fi
	   rm -f $TREE_ROOT/build_artifacts/compressed_*
       exit 0
	break ;;
    *)
        shift 2
		ARGS=$*
        echo "$ARGS BUILDING ..."

esac

NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE"
OTV_FULL_PATH="OTV_FULL_PATH:=$TREE_ROOT/$TARGET/$OTV_PATH"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"
make $NDS_BUILD_ROOT $NDS_PLATFORM $NDS_PLATFORM_TREE $NDS_STB $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS $PLATFORM XTV_BUILD_TYPE=$XTV_BUILD_TYPE $LOCAL_COMPONENTS $VERIFIER_MILS_PATH $EPG_MILS_PATH SPECIAL_TYPE=$SPECIAL_TYPE XTV_PATH=. $COMPILER $K_DRIVE $ARGS IP=$IP $MPEG4 $OTV_FULL_PATH MODE:=regular

if [ $? -ne 0 ]
then
	echo "BUILD FAILED"
	exit 1
fi
