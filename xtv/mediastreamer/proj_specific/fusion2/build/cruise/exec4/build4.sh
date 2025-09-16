#!/bin/sh

cd ../..
PWD=`pwd`

BUILD4=SAM_BCM_MIPS4K_LNUX_DARWIN_01_labrat-release

./scripts/mediastreamer/build_cruise_exec_lrt.sh 7401 4 $BUILD4 none
