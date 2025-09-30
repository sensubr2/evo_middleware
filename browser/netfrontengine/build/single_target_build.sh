#!/bin/sh

if [ $# != 7 ]
then
  echo "Error Invaild params"
  exit 1
fi
MAKER=$1
TARGET=$2
VERSION=$3
PROFILE_DIR=$4
TARGET_DIR=$5
BUILD_DEBUG=$6
TANK=$7


SRC_DIR=/src_$VERSION
INC_DIR=/inc_$VERSION

echo VERSION=$VERSION
echo SRC_DIR=$SRC_DIR
echo INC_DIR=$INC_DIR
echo PROFILE_DIR=$PROFILE_DIR

if [ $PROFILE_DIR = "nds_config_hdi" ];
then
DIR_NAME_FOR_LIB_AND_HEADER_FILE="c:/hdi/output_"$VERSION"/"$PROFILE_DIR"/target"
DIR_NAME_FOR_OBJECT_FILE="c:/hdi/output_"$VERSION"/"$PROFILE_DIR"/obj"

else
DIR_NAME_FOR_LIB_AND_HEADER_FILE="../output_"$VERSION"/"$PROFILE_DIR"/target"
DIR_NAME_FOR_OBJECT_FILE="../output_"$VERSION"/"$PROFILE_DIR"/obj"
fi


MAKER_OPTIONS=""

#######################################   RELEASE  #############################################
OUTPUT_DIR=""
OUTPUT_DIR=`echo "$DIR_NAME_FOR_LIB_AND_HEADER_FILE/$TARGET_DIR/release"`

CONFIGS=`echo "$CONFIGS" VER="$VERSION" LIB_DIR="$OUTPUT_DIR" H_DIR="$OUTPUT_DIR/h" OBJ_DIR="$DIR_NAME_FOR_OBJECT_FILE/$TARGET_DIR/release/obj/temp" SRC_DIR="$SRC_DIR" TANK="$TANK"`

if [ ! -d $OUTPUT_DIR ]
then
	mkdir -p $OUTPUT_DIR

	echo "Creating include folder "
	echo
	./copy.sh $INC_DIR $SRC_DIR $PROFILE_DIR $OUTPUT_DIR $VERSION
fi


echo
echo "Building for $TARGET in release mode ..."
if $MAKER $MAKER_OPTIONS -f $VERSION/nf_inc.mk -f $VERSION/nf_src.mk -f $VERSION/nf_def.mk  -f $TARGET $CONFIGS;
then
	echo
	echo "NetFront Release library successfully built"
	echo

else
	echo failure
	exit 1
fi


#######################################   DEBUG  #############################################

if [ $BUILD_DEBUG = "YES" ]; then

	#### TODO: Clean
	
	OUTPUT_DIR=""
	OUTPUT_DIR=`echo "$DIR_NAME_FOR_LIB_AND_HEADER_FILE/$TARGET_DIR/debug"`


	CONFIGS=`echo "$CONFIGS" LIB_DIR="$OUTPUT_DIR" H_DIR="$OUTPUT_DIR/h" OBJ_DIR="$DIR_NAME_FOR_OBJECT_FILE/$TARGET_DIR/debug/obj/temp" SRC_DIR="$SRC_DIR"`

	if [ ! -d $OUTPUT_DIR ]
	then
		mkdir -p $OUTPUT_DIR

		echo "Creating include folder "
		echo
		./copy.sh $INC_DIR $SRC_DIR $PROFILE_DIR $OUTPUT_DIR $VERSION
	fi


	echo
	echo "Building for $TARGET in debug mode ..."
	if $MAKER $MAKER_OPTIONS -f $VERSION/nf_inc.mk -f $VERSION/nf_src.mk -f $VERSION/nf_def_dbg.mk  -f $TARGET $CONFIGS;
	then
		echo
		echo "NetFront Debug library successfully built"
		echo
	else
		echo failure
		exit 1
	fi
fi


#######################################   PROFILE  #############################################
### TO BE DONE

