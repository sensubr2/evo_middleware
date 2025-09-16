#!/bin/bash

# build_mor_cunit.sh builds the image.
# The script
# 1) changes to the required env config spec
# 2) adds required compilation defines
# 3) builds for debug or release
# 4) Copies the image from the build dir to the NFS dir and changes 
#    the image name to mor_cunit so that it will be the same regardless 
#    of the STB it was compiled for. 
#    later the run script will be able to be the same for all STBs.

Usage()
{ 
    echo "Usage: $0 [clean | gdb]"
}

u_name=`uname | grep -i cygwin`
if [ -z "$u_name" ] ; then
    # linux
    VOBS_DIR=`pwd | sed 's|\(.*/vobs\).*|\1|g'`
else
    # windows
    view_name=`/usr/atria/bin/cleartool lsview -s -cview`
    VOBS_DIR=`pwd | sed "s|\(.*${view_name}\).*|\1|g"`
fi

SCRIPTS_DIR=$VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/cunit/test_projects/scripts

# Contains values of MSL_RELEASE, BUILD_TYPE, STB_TYPE, ENDIAN
source proj_params
option=$1

echo "params: EXPECTED_ENV='$ENV', BUILD_TYPE='$BUILD_TYPE', FEATURE='$FEATURE', STB_TYPE='$STB_TYPE', option='$option'"

# validate parameters
if [ "$option" = "clean" ] ; then
    export CLEAN=y
    echo "cleaning build..."
elif [ "$option" = "gdb" ] ; then
    export GDB_BUILD=y
    echo "Running build with gdb..."
elif [ ! -z "$clean" ] ; then 
    Usage
    exit
fi
if [ -z `echo $BUILD_TYPE | grep "^debug$\|^release$"` ] ; then
    echo "Error: Build type '$BUILD_TYPE' is not valid"
    Usage
    exit 1
fi
if [ -z `echo $FEATURE | grep "^pvr_only\|^dynamic\|^ip_zapper\|^pvr_netserver\|^pvr_netclient\|^pvr_abr\|^pdl_only$\|^pvr_pdl$\|^user_content_pb$\|^user_content_pb_write_to_file\|^user_content_pb_write_to_file_with_avcu_hack\|^uc_subtitles\|^ip_vod$\|^dtt$"` ] ; then
    echo "Error: feature '$FEATURE' is not valid"
    Usage
    exit 1
fi
if [ -z `echo $DRIVERS | grep "^M4$\|^M6$"` ] ; then
    echo "Error: Build type '$DRIVERS' is not valid"
    Usage
    exit 1
fi
if [ -z `echo $STB_TYPE | grep "^viasat_m6$\|^dbs$\|^bcm$"` ] ; then
    echo "Error: STB type '$STB_TYPE' is not valid"
    Usage
    exit 1
fi

# set flags according to features
if [ "$FEATURE" == "pvr_only" ] ; then
    compile_args="$compile_args MS_FLM_SIM=true CDI_ISSUE=10 MS_TEST_FORCE_NON_ABR=true" # better add support for FLM (in viasat this is required
elif [ "$FEATURE" == "pvr_pdl" ] ; then
    compile_args="$compile_args ENABLE_FT=true MS_FLM_SIM=true CDI_ISSUE=10"
elif [ "$FEATURE" == "pdl_only" ] ; then
    compile_args="$compile_args ENABLE_FT=true MS_FLM_SIM=true MS_TEST_ALARM=true DRIVERS_API=hdi"
elif [ "$FEATURE" == "pvr_netclient" ] ; then
    compile_args="$compile_args ENABLE_FT=true MS_FLM_SIM=true MS_ENABLE_PLAYBACK_FROM_HORIZONTAL_NETWORK=true CDI_ISSUE=10"
elif [ "$FEATURE" == "dtt" ] ; then
    compile_args="$compile_args  MS_FLM_SIM=true ENABLE_MS_DTT_TEST=true MS_ENABLE_DTT=true CDI_ISSUE=10"
elif [ "$FEATURE" == "dynamic" ] ; then
    compile_args="$compile_args DYNAMIC=on CDI_ISSUE=10 ENABLE_FT=true MS_FLM_SIM=true MS_TEST_FORCE_NON_ABR=true"
elif [ "$FEATURE" == "user_content_pb" ] ; then
    compile_args="$compile_args ENABLE_PLAY_FROM_NON_TS=true  CDI_ISSUE=10 MS_FLM_SIM=true"
elif [ "$FEATURE" == "user_content_pb_write_to_file" ] ; then
    compile_args="$compile_args ENABLE_PLAY_FROM_NON_TS=true  CDI_ISSUE=10 MS_FLM_SIM=true WRITE_TO_DECODERS=false"
elif [ "$FEATURE" == "user_content_pb_write_to_file_with_avcu_hack" ] ; then
    compile_args="$compile_args ENABLE_PLAY_FROM_NON_TS=true CDI_ISSUE=10 MS_FLM_SIM=true WRITE_TO_DECODERS=false USER_CONTENT_AVCU_STUB_HACK=true"
elif [ "$FEATURE" == "uc_subtitles" ] ; then
    echo "Error: feature $FEATURE not supported in mor"
    exit 1
elif [ "$FEATURE" == "pvr_abr" ] ; then
    compile_args="$compile_args ENABLE_FT=true MS_FLM_SIM=true MS_ENABLE_ABR=true CDI_ISSUE=10 MS_HIJACK_ABR=true"
    echo "compile args: $compile_args"
elif [ "$FEATURE" == "ip_vod" ] ; then
    #STB_TYPE=zapper cannot be set as tests rely on hijack of playback and record.
    compile_args="$compile_args MS_ENABLE_UDP_CLIENT=true MS_FLM_SIM=true CDI_ISSUE=10" 
    echo "compile args: $compile_args"
elif [ "$FEATURE" == "ip_zapper" ] ; then
    compile_args="$compile_args STB_TYPE=zapper MS_ENABLE_UDP_CLIENT=true MS_FLM_SIM=true CDI_ISSUE=10" 
    echo "compile args: $compile_args"
else
    echo "Error: feature $FEATURE not supported"
    exit 1
fi

# set CDI_ISSUE_10_SUPPORT according to drivers.
if [ "$DRIVERS" == "M4" ] ; then
    compile_args="$compile_args CDI_ISSUE_10_SUPPORT=false"
else
    compile_args="$compile_args CDI_ISSUE_10_SUPPORT=true UPGRADE_TO_CDI_ISSUE_10=used"
fi

compile_args="$compile_args $ENV=true"


# resolve build platform according to target STB
if [ "$STB_TYPE" == "viasat_m6" ] ; then
    platform=vtppb1
elif [ "$STB_TYPE" == "bcm" ] ; then
    platform=mrpbb1
elif [ "$STB_TYPE" == "dbs" ] ; then
    platform=enpab2
else
    echo "Error: STB type $STB_TYPE not supported yet..."
    exit 1
fi

    
# default is to check stack size of Media Streamer library
if [ -z "$CHECK_MS_STACK" ] ; then
    CHECK_MS_STACK=false
fi

# save the current dir
test_project_dir=`pwd`
test_project=`pwd | sed 's|.*/\(.*\)|\1|g'`


# build directories on NFS if needed.
mkdir -p /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project 2> /dev/null

# check current environment and if it's not the same as the expected - change it
source $SCRIPTS_DIR/change_env_if_needed.sh $ENV

# cd into the build dir
cd $VOBS_DIR/MHC_BUILD/MHC_BuildTree
export NDS_ROOT=`pwd`

# rsolve the current build
if [ -f ./current_build.tmp ] ; then
    current_build="`cat ./current_build.tmp`"
fi

# resolve the new build which we are about to do.
new_build="${ENV}-${FEATURE}-${BUILD_TYPE}"

# If moving between builds, save old build aside
if [ "$current_build" != "$new_build" ] ; then 
    if [ ! -z "$current_build" ] && [ -d ./build ] ; then
	echo mv build $current_build
	mv build $current_build
    fi
fi

# Set current build and try to move saved build back. 
if [ "$current_build" != "$new_build" ] ; then 
    # Save new build as the current build.
    echo -n "$new_build" > ./current_build.tmp
    if [ -d "$new_build" ] ; then
	echo mv $new_build build   
	mv $new_build build   
    fi
fi

# in case of clean build, remove an old build if it exists
if [ "$CLEAN" = "y" ] ; then
#if [ "$CLEAN" = "y" ] && [ -d ./build ] ; then  AKATZ, why do we need the additional condition (it doesn't work for fusion)
    /bin/rm -rf ./build    
    exit 0
fi

app=harmg4
# run the build
echo time ./make_mor_cunit $BUILD_TYPE $platform mediastreamer MS_TEST_HOOKS_ENABLED=true $compile_args MS_WARNINGS_AS_ERRORS=true MS_CHECK_STACK_SIZE=$CHECK_MS_STACK APP=$app SHIM_XINIT_USED=unsed 
time ./make_mor_cunit $BUILD_TYPE $platform mediastreamer MS_TEST_HOOKS_ENABLED=true $compile_args MS_WARNINGS_AS_ERRORS=true MS_CHECK_STACK_SIZE=$CHECK_MS_STACK APP=$app SHIM_XINIT_USED=unsed 
make_result=$?

# export TARGET. This is used in the targets.sh script (a MOR system script).
export TARGET=$platform
source projects/targets.sh

# parse nds_platform and nds_customer. These are used to find the image in the build dir.
nds_platform=`echo $NDS_PLATFORM | sed 's|NDS_PLATFORM:=||g'`
nds_customer="$CUSTOMER"

# copy results to NFS to .../build/$USER/cunit/$test_project
if [ $make_result -eq 0 ] ; then
    # copy the image from the build dir to the NFS
    echo /bin/cp -rf build/$platform/$app/$BUILD_TYPE/$nds_platform/fs/NDS /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project
    /bin/cp -rf build/$platform/$app/$BUILD_TYPE/$nds_platform/fs/NDS /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project
    echo /bin/cp -f $test_project_dir/../../*.sh /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/bin/
    /bin/cp -f $test_project_dir/../../*.sh /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/bin/
    if [ "$FEATURE" == "pvr_netclient" ] ; then
	rm -f /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
	echo "copy DBS config file..."
	echo /bin/cp -rf $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.DBS /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
	/bin/cp -rf $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.DBS /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
    fi
    if [ "$FEATURE" == "ip_vod" ] ; then
	rm -f /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
	echo "copy GET_ZAPPER file..."
	echo /bin/cp -rf $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.GETZAPPER /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
	/bin/cp -rf $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.GETZAPPER /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
    fi
    
    
    echo "Enable playback and record for testing purposes"
    echo "delete this when LLT is integrated..."
    sed -i "s|MaxLocalPlaybacks=0|MaxLocalPlaybacks=1|" /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
    sed -i "s|MaxLocalRecordings=0|MaxLocalRecordings=1|" /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
#    sed -i "s|MaxUserContentPlaybacks=0|MaxUserContentPlaybacks=1|" /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG  
    if [ "$FEATURE" == "dtt" ] ; then    
	sed -i "s|MaxDTTConnections=0|MaxDTTConnections=1|" /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project/NDS/config/MS.CFG
    fi
    
fi

if [ "$GDB_BUILD" = "y" ] ; then
    
    cd -
    
    echo /users/ms/bin/create_debug_image.sh
    /users/ms/bin/create_debug_image.sh
fi

# exit and return error code.
exit $make_result
