#!/bin/sh

INC_DIR=$1
SRC_DIR=$2
PROFILE_DIR=$3
OUTPUT_DIR=$4
VERSION=$5

#echo "Copying now"
#echo $INC_DIR
#echo $SRC_DIR
#echo $PROFILE_DIR
#echo $OUTPUT_DIR

mkdir $OUTPUT_DIR/h
cp -rf ../$INC_DIR/browserlib $OUTPUT_DIR/h
cp -rf ../$INC_DIR/eblsrc $OUTPUT_DIR/h
mkdir $OUTPUT_DIR/h/nds

if [ $VERSION = "3_5" ]; then
	cp -rf ../$INC_DIR/nds $OUTPUT_DIR/h
	cp ../$INC_DIR/$PROFILE_DIR.h $OUTPUT_DIR/h/nds/slim/config/nds_config.h
elif [ $VERSION = "4_2" ]; then
    cp -rf ../$INC_DIR/nds $OUTPUT_DIR/h
    cp ../$INC_DIR/$PROFILE_DIR.h $OUTPUT_DIR/h/nds/slim/config/nds_config.h
else
	cp -rf ../$INC_DIR/$PROFILE_DIR/* $OUTPUT_DIR/h/nds
fi


#echo "Copy Completed"
