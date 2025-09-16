#!/bin/sh

cd ../..
PWD=`pwd`

RUN4=SAM_BCM_MIPS4K_LNUX_DARWIN_01_labrat-release
./scripts/mediastreamer/run_cruise_exec_lrt.sh 7401 4 $RUN4 "Tests on 7401 (release version)"



