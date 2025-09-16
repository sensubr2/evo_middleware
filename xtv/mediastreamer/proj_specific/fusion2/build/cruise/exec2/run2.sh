#!/bin/sh

cd ../..
PWD=`pwd`

RUN2=SAM_BCM_MIPS4K_LNUX_DARWIN_01_labrat-debug
# run cruise test on 7401.
./scripts/mediastreamer/run_cruise_exec_lrt.sh 7401 2 $RUN2 "Tests on 7401 (full debug version)"

