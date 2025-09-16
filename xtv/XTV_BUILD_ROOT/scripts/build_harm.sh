#! /bin/sh

BUILD_TYPE=$1
TARGET=$2
HARM_TYPE=$3
OPERATION=$4
PROJECT=harm_g4
LOCAL_COMPONENTS=
PROJ_NAME=
TREE_ROOT=`cygpath -m "$NDS_ROOT"`
#Usage to be called in case of bad parameters to the shell
Usage()
{
echo "Usage: sh scripts/build_harm.sh <build-type (debug|nondebug|debug_fld|buildall)> <platform (dsnh|dcnt|dncu|fbop|mbop4|mbos4|ibop_sd|ibos)> <harm type (fs|rasp|prclr|prscr|all)> <clean - OPTIONAL> <extra parameters>"
}

export PROJECT=$PROJECT
export TARGET=$TARGET
. $NDS_ROOT/tools/generic/platforms.sh
export BOXTYPE=
. $NDS_ROOT/tools/generic/k_drive_checking.sh

FULLSTACK=`echo $* | grep FULLSTACK`
if [ "$FULLSTACK" ]
then
FULLSTACK=`echo $TARGET | tr  '[a-z]' '[A-Z]'`

echo "building with FULLSTACK! FULSTACK is $FULLSTACK"
else
FULLSTACK=HARM_G4
fi

if [ "$HARM_TYPE" = clean ] ;
then
        echo "CLEANING ..."
	rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$TARGET
	rm -f -R ./$FULLSTACK/nds/xtvser/test_tools/xtvharm_g4/libs/$TARGET/$BUILD_TYPE
	exit 0;
fi

if [ "$BUILD_TYPE" = buildall ] ;
then
	sh $NDS_ROOT/scripts/build_harm.sh debug $TARGET all
	if [ $? -ne 0 ]; then exit 1 
	fi
	sh $NDS_ROOT/scripts/build_harm.sh nondebug $TARGET all
	exit 0;
fi
export BUILD_TYPE=$BUILD_TYPE
. $NDS_ROOT/tools/generic/build_type.sh

case "$HARM_TYPE" in

    fs)
	HARM_OPT=fs
	break ;;
	rasp)
	HARM_OPT=rasp
	break ;;
	prclr)
	HARM_OPT=prclr
	break ;;
	prscr)
	HARM_OPT=prscr
	break ;;	
	all)
	sh $NDS_ROOT/scripts/build_harm.sh $BUILD_TYPE $TARGET fs
	if [ $? -ne 0 ]; then exit 1
	fi
	sh $NDS_ROOT/scripts/build_harm.sh $BUILD_TYPE $TARGET rasp
	if [ $? -ne 0 ]; then exit 1 
	fi
	sh $NDS_ROOT/scripts/build_harm.sh $BUILD_TYPE $TARGET prclr 
	if [ $? -ne 0 ]; then exit 1 
	fi
	sh $NDS_ROOT/scripts/build_harm.sh $BUILD_TYPE $TARGET prscr
	if [ $? -ne 0 ]; then exit 1 
	fi
	exit 0
	break ;;
    *)
		shift 3
		ARGS=$*
        echo "$ARGS BUILDING ..."

esac

#exporting the argument line in order to see if COMP is defines
export $*
echo COMP is $COMP

case "$OPERATION" in

    clean)
	   echo "CLEANING ..."
	   rm -f -R $TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$TARGET/harmonizer/$HARM_TYPE/*
	   rm -f ./$FULLSTACK/nds/xtvser/test_tools/xtvharm_g4/libs/$TARGET/$BUILD_TYPE/harmonizer_"$HARM_TYPE"_"$BUILD_TYPE".*
           rm -f -R ./$FULLSTACK/nds/xtvser/test_tools/xtvharm_g4/libs/$TARGET/$BUILD_TYPE/Libs_$HARM_TYPE/*
       exit 0
	break ;;
    *)
		shift 3
		ARGS=$*
        echo "$ARGS BUILDING ..."

esac

case "$TARGET" in

    dcnt)
	PROJ_NAME=directv;
	break ;;
    dsnh)
	PROJ_NAME=directv;
	break ;;
	dsnp)
	PROJ_NAME=directv;
	break;;
	lsnp)
	PROJ_NAME=directv;
	break;;
	*)
esac
echo "harm proj is: $HARM_PROJ";
NDS_BUILD_ROOT="NDS_BUILD_ROOT:=$TREE_ROOT/build_artifacts/$PROJECT/$BUILD_TYPE/$SPECIAL_TYPE"
NDS_PROJECT="NDS_PROJECT:=$PROJECT"

make $NDS_BUILD_ROOT $NDS_PLATFORM NDS_PLATFORM_TREE=$FULLSTACK HARM_TYPE=$HARM_TYPE $NDS_STB $NDS_PROJECT $NDS_BUILD_TYPE NDS:=$NDS OS:=$OS $PLATFORM XTV_BUILD_TYPE=$XTV_BUILD_TYPE $LOCAL_COMPONENTS $OCP_LOCATION XTV_PATH=. PROJ_NAME=$PROJ_NAME $K_DRIVE $ARGS MODE:=harmg4

if [ $? -ne 0 ]
then
	echo "BUILD FAILED"
	exit 1
fi


