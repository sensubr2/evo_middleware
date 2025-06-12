#!/bin/sh
gp_root='/home/NDS-UK/pardoej'
gp_run=$gp_root"/src/klocwork_gp_KWTOOLS_MAIN/vobs/NDS_TOOLSETS/KWTOOLS/KW-SUPPORT/kwgprun.sh"
gp_conf=$gp_root"/src/klocwork_gp_KWTOOLS_MAIN/vobs/NDS_TOOLSETS/KWTOOLS/KW-SUPPORT/conf/gp.d"
gp_log=$gp_root"/kw/logs"

$gp_run $gp_conf/$1.conf &> $gp_log/$1_SCAN_`date +%F-%H_%M_%S`.log
