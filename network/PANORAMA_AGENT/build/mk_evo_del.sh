#!/bin/bash

set -x

function mk_lib(){
    BLD_PATH=bld_evo/$1_$3
    mkdir -vp $BLD_PATH
    #echo building $1 $3
    LOG=${BLD_PATH}/bld.log
    find BLD_PATH/ -name "pan_main*" -delete 2> /dev/null 
    ./makecomponent.sh -p $1 -t $3 -b $PWD/$BLD_PATH -e "\"PAN_MK_TRG:=lib PAN_MK_MW:=evo PAN_MK_PROJ:=evolution PAN_BUILD_VER:=EVO_${BL}_${3}\"" &> $LOG 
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

for T in debug #release
do for P in "enpab2 bla"
    do mk_lib $P $T &
  done
done



