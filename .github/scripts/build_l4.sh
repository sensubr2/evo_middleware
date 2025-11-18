#!/bin/bash

PROJECT_DIR=$1
BUILD_CMD=$2
LOGFILE=$3

cd "$PROJECT_DIR/code/build_system" || exit 1
echo ">> Running build in $(pwd)"

# Fail if any part of a pipeline fails
set -o pipefail

# Run build, log output
eval "$BUILD_CMD" 2>&1 | tee "$LOGFILE"

status=$?

# Prepare NFS output directory (project + build id)
if [ -n "$NFS_PATH" ] && [ -n "$BUILD_ID" ]; then
    FILE_PATH="$NFS_PATH/$(basename "$PROJECT_DIR")/$BUILD_ID"
    echo ">> Copying logs to $FILE_PATH"
    #sudo -u evogen mkdir -p "$FILE_PATH"
    #sudo -u evogen cp "$LOGFILE" "$FILE_PATH/"
    mkdir -p "$FILE_PATH"
    cp "$LOGFILE" "$FILE_PATH/"
fi

exit $status
