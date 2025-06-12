#!/bin/bash

OUTPUTLOG=${1:-outputPlayer.log}

make buildPlayer || exit 1

export GST_DEBUG_NO_COLOR=1
export LD_LIBRARY_PATH=${PWD}/buildroot/player_opts/test/AbrPlayer:/usr/local/lib

LOGFILE=${PWD}/${OUTPUTLOG}
pushd test/AbrPlayer
  python AbrPlayer.py > ${LOGFILE}
popd
