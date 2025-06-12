#!/bin/bash

FILENAME=$1
DEST=$2

mkdir -p $DEST
MD5=$(md5sum "$FILENAME" | cut -f 1 -d ' ')
echo "Copying $FILENAME to $DEST/$MD5"
cp "$FILENAME" "$DEST/$MD5"
