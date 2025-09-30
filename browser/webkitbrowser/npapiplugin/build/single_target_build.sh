#!/bin/sh


MAKER=$1
TARGET=$2
DIR_NAME=$3
TARGET_DIR_NAME=$4

DIR=../$DIR_NAME
SRC_DIR=/$DIR_NAME/code
INC_DIR=/$DIR_NAME/include

echo SRC_DIR=$SRC_DIR
echo INC_DIR=$INC_DIR

MAKER_OPTIONS=""

#######################################   RELEASE  #############################################
OUTPUT_DIR=""
OUTPUT_DIR=$DIR"/out/$TARGET_DIR_NAME/release"

CONFIGS=`echo "$CONFIGS" LIB_DIR="$OUTPUT_DIR" H_DIR="$INC_DIR" OBJ_DIR="$OUTPUT_DIR/obj/temp" SRC_DIR="$SRC_DIR" `

if [ ! -d $OUTPUT_DIR ]
then
	mkdir -p $OUTPUT_DIR
fi


echo
echo "Building for $TARGET in release mode ..."
if $MAKER $MAKER_OPTIONS -f $DIR/inc.mk -f $DIR/src.mk -f $TARGET $CONFIGS;
then
	echo
	echo "NetFront Release library successfully built"
	echo

else
	echo failure
	exit 1
fi

