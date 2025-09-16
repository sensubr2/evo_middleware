#! /bin/sh

###########################################################################################################
# This scripts compile for all platforms, including for NSNP. Plus for NSNP, runs all the tests dor all the projects
###########################################################################################################

# run Michal's tool
# $NDS_ROOT/NSNP/nds/xtvser/rcm/scripts/all_platforms_except_NSNP.sh
# NSNP compile and run all in debug
$NDS_ROOT/NSNP/nds/xtvser/rcm/scripts/compile_and_run_all.sh -m debug -p all
# NSNP only compile all in non debug
$NDS_ROOT/NSNP/nds/xtvser/rcm/scripts/all_lrt_targets.sh nondebug all

