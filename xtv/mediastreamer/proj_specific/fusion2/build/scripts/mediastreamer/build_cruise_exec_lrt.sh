#!/bin/bash

Usage()
{
    echo "Usage: build_cruise_exec_lrt.sh <platform (stbs|7401)> <build_num> <build_name> <debug_level (full|high|normal|none)>"
}

# change to w drive to make path shorter 
# (labrat code generator is having problems when the path is long)
cd ../../..
NET USE W: /DELETE > /dev/null
subst w: /d > /dev/null
subst w: `cygpath -w $PWD`
cd /cygdrive/w/CMS_MEDIA_SERVICES/MSM/build


platform=$1 # 7401 or stbs
build_num=$2 # the number of the exec (1,2,3....)
build_name=$3 # the name of the build (The build directory will be 
              # $FUSION_MS_BUILD_ROOT\$build_name or c:/fusion/build/$build_name 
debug_level=$4 # none/normal/full (This value will be exported as MS_DEBUG_LEVEL
build_root=
if [ -z "$FUSION_MS_BUILD_ROOT" ] ; then
    build_root="/cygdrive/c/fusion/build/"
elif [ "$FUSION_MS_BUILD_ROOT" = "view" ] ; then
    build_root=`pwd`/output/
else
    build_root=$FUSION_MS_BUILD_ROOT/
fi

# make sure the script must be ran from the MSM/build dir
if [ -z `echo $PWD | grep "MSM/build$"` ] ; then
    echo "This script must be ran from the MSM/build directory"
    exit 1
fi

# do sanity tests to all the parameters 
if [ $# -ne 4 ] ; then
    Usage
    exit 1
fi
if [ -z `echo $platform | grep "^stbs$\|^7401$"` ] ; then
    echo "Error: Platform '$platform' is not valid"
    Usage
    exit 1
fi
if [ -z `echo $build_num | grep ^[1-9][0-9]*` ] ; then
    echo "Error: Build number '$build_num' is not valid"
    Usage
    exit 1
fi
if [ -z `echo $debug_level | grep "^full$\|^high$\|^normal$\|^none$"` ] ; then
    echo "Error: debug_level '$debug_level' is invalid"
    Usage
    exit 1
fi

# Export the required debug level. MediaStreamer's makefile will use this value to set the required trace level 
export MS_DEBUG_LEVEL=$debug_level
if [ "$debug_level" = "none" ] ; then
    diag_level=__DIAG_RELEASE
else
    diag_level=__DIAG_DEBUG
fi

# (if needed) create the exec directory for cruise. Cruise control files will be in this directory.
mkdir -p /cygdrive/c/fusion/cruise/exec$build_num

# clean old files from this dir
rm -f /cygdrive/c/fusion/cruise/exec$build_num/* 

# mount windows vobs just in case
./scripts/mediastreamer/mount_win_vobs.sh 2>1 1>/dev/null

# build mediastreamer with labrat tests for fusion. 
# Note LABRAT_FOR_FUSION is a define that enables some fusion macros in labrat (SYSTEM_STATUS_IS_OK)
# __DIAG_DEBUG - enables diag. Of course if debug level is none - we would have no calls to diag.
sh components/tests/labrat/src/runmake_lrt.sh media_services msm $platform -s mediastreamer -r `cygpath -w $build_root | sed 's|\\\\|/|g'`$build_name LABRAT_FOR_FUSION $diag_level LABRAT_LOGGING_DISABLED

# store the result of the build
res=$?

# Create 0.txt or 1.txt to notify cruise control if build failed or succeeded. (this is how cruise control works ?@#$)
if [ $res -eq 0 ] ; then
	echo "pass">/cygdrive/c/fusion/cruise/exec$build_num/0.txt

	if [ $platform = "stbs" ] ; then
 	    # NOTE: removing all files first as some of them might be read only
	    rm -f /cygdrive/c/fs/NDS/config/*
 
            # Copy the config and stream files to the NDS dir
            cp -r -u $build_root/$build_name/NDS_INTEL_X86_WIN_STBS_01/fs /cygdrive/c/

            # create a temp dir if it does not exis
	    mkdir -p /cygdrive/c/tmp/ms/streams 
	    mkdir -p /cygdrive/c/tmp/ms/recordings

	    # copy stream to temp if they weren't copied before 
	    # (to avoid repeated copies from homenet
	    echo "Copying streams from homenet..."
	    cp -r -u //homenet/mnt_ms/stb_storage/streams/cruise/* /cygdrive/c/tmp/ms/streams/.

	    # copy stream from temp dir to new NDS dir
	    echo "Copying streams to NDS dir..."
            cp -r -u /cygdrive/c/tmp/ms/streams /cygdrive/c/fs/NDS/.

	    # make dir for output
            mkdir -p /cygdrive/c/fs/NDS/recordings #directory for recording

            # rename the dll name so that the STBS configuration for running cruise control will run our build
            mv /cygdrive/c/fs/NDS/bin/labrat_mediastreamer_process.dll /cygdrive/c/fs/NDS/bin/Cruise_Process.dll

	elif [ $platform = "7401" ] ; then
	    cp -r -u $build_root/$build_name/SAM_BCM_MIPS4K_LNUX_DARWIN_01/fs/NDS \
		//homenet/mnt_ms/stb_storage/7401_fs/build/$USER/.
	else
	    echo "Error: Invalid platform"
	    exit 1
        fi
else
	echo "fail">/cygdrive/c/fusion/cruise/exec$build_num/1.txt	
fi

echo "Done"

# return the result of the build 
exit $res
