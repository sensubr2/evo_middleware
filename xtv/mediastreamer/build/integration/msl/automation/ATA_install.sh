#!/bin/sh
set -e

NumOfArgs=2
if [ $# -ne $NumOfArgs ];then
    echo "invalid argument count! ($# instead of $NumOfArgs)"
	echo "Usage: `basename $0` <tar_file> <out_dir>"
	exit 1
fi

TAR_FILE=$1
OUT_DIR=$2

test -d $OUT_DIR || mkdir -p $OUT_DIR

echo "installing ATA software..."
echo "log at $OUT_DIR/`basename $0`.log"
tar xvfz $TAR_FILE -C $OUT_DIR > $OUT_DIR/`basename $0`.log
echo "Done"
