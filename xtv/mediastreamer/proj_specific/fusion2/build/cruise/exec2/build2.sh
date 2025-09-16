#!/bin/sh

cd ../..
PWD=`pwd`

BUILD2=SAM_BCM_MIPS4K_LNUX_DARWIN_01_labrat-debug
./scripts/mediastreamer/build_cruise_exec_lrt.sh 7401 2 $BUILD2 full

