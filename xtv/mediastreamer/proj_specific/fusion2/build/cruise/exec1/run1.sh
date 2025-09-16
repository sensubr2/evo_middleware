#!/bin/sh

cd ../..
PWD=`pwd`

RUN1=NDS_INTEL_X86_WIN_STBS_01_labrat-debug
# run cruise test on stbs.
./scripts/mediastreamer/run_cruise_exec_lrt.sh stbs 1 $RUN1 "Tests on STBS (full debug version)"

