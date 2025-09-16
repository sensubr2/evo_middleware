#!/bin/sh

VOBS_DIR=`pwd | sed 's|\(.*/vobs\).*|\1|g'`
SCRIPTS_DIR=$VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/cunit/test_projects/scripts

cleartool setcs -stream
source $SCRIPTS_DIR/change_env_if_needed.sh  MHA_Env

