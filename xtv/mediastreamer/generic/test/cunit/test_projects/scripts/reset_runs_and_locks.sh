#!/bin/bash
source common.sh #for lock folder
cd $LOCKS_FOLDER
locks=`ls -l | grep $USER | sed 's|.* \([^ ]*$\)|\1|'`
if [ ! -z "$locks" ] ; then  
    /bin/rm `ls -l | grep $USER | sed 's|.* \([^ ]*$\)|\1|'`
fi
killall build_fusion_cunit.sh 2>/dev/null
killall build_mor_cunit.sh 2>/dev/null
killall auto_run.sh 2>/dev/null
killall run_cunit.sh 2>/dev/null
killall run.sh 2>/dev/null
