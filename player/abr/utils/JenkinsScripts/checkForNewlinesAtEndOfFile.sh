#!/bin/bash

SOURCE_PATH=$1

findFilesWithoutNewline()
{
    local base_dir="${1}"
    pushd $base_dir > /dev/null
        find -type f \( -name '*.cpp' -o -name '*.h' -o -name '*.c' \) -print0 | xargs -0 -L1 bash -c 'A=$0; test "$(tail -c 1 "${A}")" && echo "No new line at end of ${A}"'
    popd > /dev/null
}

if [ "x$SOURCE_PATH" == "x" ]; then
  findFilesWithoutNewline $PWD
else
  findFilesWithoutNewline $SOURCE_PATH
fi
