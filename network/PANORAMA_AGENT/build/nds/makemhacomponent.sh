#!/bin/bash
# =========================================================================
# Name    : makemhacomponent.sh
# =========================================================================
# Input data:
#           - <Output folder>
#           - <Target name>
# =========================================================================
# Output data:
#           - Output source tree in given <output folder>
#           - Cleaned up data in <output folder>/dist
# =========================================================================
# Prerequisite: This script must be called within a MHA ClearCase component
#           from <COMPONENT_ROOT>/build/nds/ 
# =========================================================================
########## DO NOT TOUCH THIS LINE 
source ./generic_makemhacomponent.sh
########## DO NOT TOUCH THIS LINE 

set -x

function mk_lib(){
    BLD_PATH=$MHA_BUILD_OUTPUT_ABSOLUTE/$1_$3_$4
    mkdir -vp $BLD_PATH
    echo building $1 $3 $4
    find $BLD_PATH/ -name "pan_main*" -delete 2> /dev/null 
    cd $MHA_COMPONENT_ROOT/build/
    PAN_MK_CMC=NO
    if [ $4 == zon ]
	then PAN_MK_CMC=YES
    fi
    find $BLD_PATH/ -name "libpanorama_agent_mha.a" -delete
    $MHA_COMPONENT_ROOT/build/makecomponent.sh -p $1 -t $3 -b $BLD_PATH -e "\"LOCAL_COMPONENTS:=../projects/pan_bld/lib_mha_del PAN_MK_TRG:=lib PAN_MK_MW:=mha PAN_MK_PROJ:=$4 PAN_BUILD_VER:=KDG_1 COMPILER_ROOT=$MHA_CC_DIR_ABSOLUTE PAN_MK_CFG_PROFILES:=PAN_MHA_DEL PAN_MK_CFG_PROFILES+=PAN_MHA_DEL_$4 PAN_MK_CMC:=$PAN_MK_CMC \""

    libPan=`find $BLD_PATH/ -name "libpanorama_agent_mha.a"`
    [[ -n  "$libPan" ]]
    check_status 

    DIST=$MHA_BUILD_OUTPUT_ABSOLUTE/$(basename $MHA_COMPONENT_ROOT)/dist/$2/$4/$3
    mkdir -vp $DIST/lib
    check_status 
    cp -v  $libPan $DIST/lib/libpanorama_agent.a
    check_status 
    mkdir -vp $DIST/inc
    check_status 
    mkdir -vp $DIST/cfg
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/nds/mhap.mk $DIST
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/gen/export/panmw.h $DIST/inc
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/gen/export/panmw_common.h $DIST/inc
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/gen/export/pan_cmd_reboot_reset.h $DIST/inc
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/proj/$4/pan_params.h $DIST/inc/$4_pan_params.h
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/nds/pan_params.h $DIST/inc/voda_pan_params.h
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/proj/$4/pan_enums.h $DIST/inc    
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/gen/libpan.h $DIST/inc
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/gen/pan_tracker.h $DIST/inc
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/src/server/gen/libpan_opts.h $DIST/inc
    check_status 
    cp -vf $MHA_COMPONENT_ROOT/build/components/darwin_system_platform_components/panorama_agent/inc/config/dynamic_dm.csv $DIST/cfg
    check_status 
    find $BLD_PATH -name "pan.cfg" -exec cp -vf '{}' $DIST/cfg \;
    check_status 
    cd -
}

ln -s ../../../FUSIONOS/FOS_INC/nds $MHA_COMPONENT_ROOT/build/components/system_libraries/systemcommon/inc/nds

if [[ $MHA_TARGET == BCM_LNX* ]]
then
	for T in release debug
	do for P in "kdgsam $MHA_TARGET" "kdgflip FLIP" ########## FLIP not yet known as an official MHA target by ci -> building FLIP when building BCM_LNX_1_0_0...
	    do for proj in kdg zon
	      do mk_lib $P $T $proj
	    done
	  done
	done
else
	for T in release debug
	do for P in "kdgsag $MHA_TARGET" 
	    do for proj in kdg zon
	      do mk_lib $P $T $proj
	    done
	  done
	done
fi

build_epilogue

