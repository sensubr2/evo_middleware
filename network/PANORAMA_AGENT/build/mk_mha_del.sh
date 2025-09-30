#!/bin/bash

set -x

function mk_lib(){
    BLD_PATH=bld_mha/$1_$3
    mkdir -vp $BLD_PATH
    TRG_DIR=$DEL_ROOT/$2/lib/$3
    mkdir -vp $TRG_DIR
    #echo building $1 $3
    LOG=${BLD_PATH}/bld.log
    find BLD_PATH/ -name "pan_main*" -delete 2> /dev/null 
    ./makecomponent.sh -p $1 -t $3 -b $PWD/$BLD_PATH -e "\"PAN_MK_TRG:=lib PAN_MK_MW:=mha PAN_MK_PROJ:=kdg PAN_BUILD_VER:=KDG_${BL}_${3}\"" &> $LOG 
    if [[ $? = 0 ]] 
        then echo "$1 $3 - success"
        find $BLD_PATH/ -name "libpanorama_agent_mha.a" -exec cp -v '{}' $TRG_DIR/libpanorama_agent.a \;
    else 
        echo "$1 $3 - failure logfile $LOG"
        return 1
    fi
}

export BL
if [[ "$1" != "" ]]
then
	BL=$1
else
	BL=`cleartool lsbl -com PANORAMA_AGENT@/vobs/STB_CONNECTIVITY_PROJECTS/ -cview -s | tail -1`
	BL=${BL#PANORAMA_AGENT_}
	BL=${BL%_`cleartool lsstream -s`}
fi
echo version=$BL

export DEL_ROOT=del/kdg/$BL
rm -rf $DEL_ROOT
mkdir -vp $DEL_ROOT

for T in release debug
do for P in "kdgsam bcm_lnx_cc1_0_0" "kdgsag st40_cc14_0_1" "kdgflip flip"
    do mk_lib $P $T &
  done
done

mkdir -vp $DEL_ROOT/inc
cp -vf components/darwin_system_platform_components/panorama_agent/src/server/gen/export/* $DEL_ROOT/inc
#cp -vf components/darwin_system_platform_components/panorama_agent/src/server/gen/export/pan_common.h $DEL_ROOT/inc
cp -vf components/darwin_system_platform_components/panorama_agent/src/server/mha/pan_params.h $DEL_ROOT/inc

echo "Panorama for KDG - Release Notes

Clearcase baseline: `cleartool lsbl -com PANORAMA_AGENT@/vobs/STB_CONNECTIVITY_PROJECTS/ -cview -s | tail -1`@/vobs/STB_CONNECTIVITY_PROJECTS/

Resolved P/CR:
--------------

Open P/CR:
----------

Data Model Changes:
-------------------

Other:
------" > $DEL_ROOT/release_notes.txt

wait





