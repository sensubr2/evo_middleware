#!/bin/bash
source common.sh #for lock folder
cd $LOCKS_FOLDER
locks=`ls -l | grep $USER | sed 's|.* \([^ ]*$\)|\1|'`
if [ ! -z "$locks" ] ; then  
    /bin/rm `ls -l | grep $USER | sed 's|.* \([^ ]*$\)|\1|'`
fi
