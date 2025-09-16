#!/bin/sh

cd ../..
PWD=`pwd`

RUN3=NDS_INTEL_X86_WIN_STBS_01_labrat-release
./scripts/mediastreamer/run_cruise_exec_lrt.sh stbs 3 $RUN3 "Tests on STBS (release version)"



