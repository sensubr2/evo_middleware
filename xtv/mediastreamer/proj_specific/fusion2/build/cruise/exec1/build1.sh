#!/bin/sh

cd ../..
PWD=`pwd`

BUILD1=NDS_INTEL_X86_WIN_STBS_01_labrat-debug
./scripts/mediastreamer/build_cruise_exec_lrt.sh stbs 1 $BUILD1 full
