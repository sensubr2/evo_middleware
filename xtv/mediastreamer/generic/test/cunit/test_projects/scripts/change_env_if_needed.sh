#!/bin/sh

expected_env=$1
current_env=`cleartool catcs | grep /view | sed 's|.*/view/\(.*\)|\1|'`

if [ "$current_env" != "$expected_env" ] ; then
    export SILENT_CHANGE_ENV=y
    source $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/tools/bin/ms_change_env.sh $expected_env
fi