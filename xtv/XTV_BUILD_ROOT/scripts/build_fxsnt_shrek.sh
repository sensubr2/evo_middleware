#! /bin/sh

BUILD_TYPE=$1
TARGET=$2
OPERATION=$3
PROJECT=fxsnt_shrek
LOCAL_COMPONENTS=
IP=

TREE_ROOT=`cygpath -m "$NDS_ROOT"`
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/fxsnt_shrek.sh <build-type (debug|nondebug|debug_fld)> <platform (fsop|fbop|fb2op|mysky1)> <clean - OPTIONAL> <extra parameters>"
}
export TREE_ROOT=$TREE_ROOT
export TARGET=$TARGET
. $NDS_ROOT/tools/generic/platforms.sh

export BUILD_TYPE=$BUILD_TYPE
. $NDS_ROOT/tools/generic/build_type.sh

. $NDS_ROOT/tools/generic/k_drive_checking.sh


MILS_SPECIAL=`echo $* | grep MILS=`
XDAT_SPECIAL=`echo $* | grep XDAT=on`
XDEBUG_IP_SPECIAL=`echo $* | grep XDEBUG_IP=on`

if [ "$XDEBUG_IP_SPECIAL" ]
then
IP=_ip
fi

#exporting the argument line in order to see if COMP is defines
export $*
echo COMP is $COMP$IP

if [ "$XDAT_SPECIAL" ]
then
SPECIAL_TYPE=xdat
fi
if [ "$MILS_SPECIAL" ]
then
SPECIAL_TYPE=mils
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
       rm -f -R $TREE_ROOT/$TARGET/nds/ams/libs/"$COMP"*"$IP"_"$BUILD_TYPE".*
		else
			if [ "$COMP" = "ams" -o "$COMP" = "ams_for_iq2" ]
			then
				find $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/ams* | xargs rm -f -R
				find $TREE_ROOT/$TARGET/nds/ams/libs -name *ams_*${BUILD_TYPE}*.* -type f | xargs rm -fr
				find $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/generic | xargs rm -f -R
		else
			find $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET -name *"$COMP"* -type d -and \! -wholename "*ip*" | xargs rm -f -R
			find $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/$TARGET/*/*"$COMP"* -type d -and \! -wholename "*ip*" | xargs rm -f -R
			find ./$TARGET/$NDS/xtvser_build/$BUILD_TYPE/$SPECIAL_TYPE/*"$COMP"* -type f -and \! -wholename "*ip*" | xargs rm -f -R 
		fi
		fi
		
	   rm -f $TREE_ROOT/build_artifacts/compressed_*
       exit 0
	break ;;
    *)
		shift 2
		ARGS=$*
        echo "$ARGS BUILDING ..."

esac

cd $NDS_ROOT

NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE/"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"
NDS_PLATFORM_TREE="NDS_PLATFORM_TREE:=$TARGET"
BOXTYPE="BOXTYPE:=$BOXTYPE"
BOXTYPE_VERSION="BOXTYPE_VERSION:=$BOXTYPE_VERSION"
TOOLSET_NAME="TOOLSET_NAME:=$TOOLSET_NAME"


make $NDS_BUILD_ROOT $NDS_PLATFORM_TREE $NDS_PLATFORM $NDS_STB $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS $PLATFORM XTV_BUILD_TYPE=$XTV_BUILD_TYPE $LOCAL_COMPONENTS SPECIAL_TYPE=$SPECIAL_TYPE XTV_PATH=. $COMPILER $K_DRIVE $ARGS $MPEG4 $BOXTYPE $BOXTYPE_VERSION $TOOLSET_NAME MODE:=regular

if [ $? -ne 0 ]
then
	echo "BUILD FAILED"
	exit 1
fi
