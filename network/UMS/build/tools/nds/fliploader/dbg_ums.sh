#!/bin/sh

# This script must be in the output path, just above the fs directory.

DIR=`dirname $0`

mkdir -p ${DIR}/fs/fifo

DBG_BIN=${DIR}/fliploader
GDB_ARGS="--eval-command=\"break fliploader_run_main\" --eval-command=\"run ${DIR}/fs ${DIR}/fs/NDS/bin/ums_test.so $@\""

if [ "x${DISPLAY}" = "x" ] ; then
 CMD="gdbtui ${DBG_BIN} ${GDB_ARGS}"
else
 CMD="ddd ${DBG_BIN} --gdb ${GDB_ARGS}"
fi

echo ${CMD}
eval ${CMD}
