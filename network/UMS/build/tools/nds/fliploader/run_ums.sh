#!/bin/sh

# This script must be in the output path, just above the fs directory.

DIR=`dirname $0`

mkdir -p ${DIR}/fs/fifo

${DIR}/fliploader ${DIR}/fs ${DIR}/fs/NDS/bin/ums_test.so $@
