#!/bin/sh
gp_root='/home/NDS-UK/pardoej'
gp_sync=$gp_root"/kwgpsync_all.sh"
gp_log=$gp_root"/kw/logs"

$gp_sync $1 &> $gp_log/$1_SYNC_`date +%F-%H_%M_%S`.log
