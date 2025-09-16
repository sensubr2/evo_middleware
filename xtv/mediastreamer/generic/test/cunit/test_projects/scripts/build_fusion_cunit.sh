#!/bin/bash

Usage()
{ 
    echo "Usage: $0 [-clean] [[-make-arg <makefile_argument>]...]"
    echo "$0: Script must run from within a test project directory"
    echo "$0: Arguments to the script are read from the \"proj_params\" file under that directory"
    echo "$0: Each makefile argument must have a separate -make-arg option"
    exit 1
}

VOBS_DIR=`pwd | sed 's|\(.*/vobs\).*|\1|g'`
SCRIPTS_DIR=$VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/cunit/test_projects/scripts

source $SCRIPTS_DIR/common.sh

# Contains values of MSL_RELEASE, BUILD_TYPE, STB_TYPE, ENDIAN
source proj_params

# Contains functions to run before and after the make (accoring to params in proj_params)
if [ -f pro_epi_log.sh ] ; then 
    source pro_epi_log.sh
fi

# remove files that were created either in the run process or in previous builds
# and prevent compilation
DeleteSomeFiles

CLEAN="n"
MSL_CLEAN=""

if [ $STB_TARGET == "CANALD-KAON7356-01" ] ; then
RUNMAKE_ARGS="MS_WARNINGS_AS_ERRORS=false"
else
RUNMAKE_ARGS="MS_WARNINGS_AS_ERRORS=true"
fi

TEST_PROJECT_EXTENTION=""
PC_COMPILATION=""

# take in parameters
while [ $# -gt 0 ] ; do
    case $1 in
	-clean)
	    CLEAN="y"
	    shift
	    ;;
	-make-arg)
	    shift
	    RUNMAKE_ARGS="$RUNMAKE_ARGS $1"
	    shift
	    ;;
	-view-build-root)
	    TEST_PROJECT_EXTENTION=`cleartool lsview -short -cview`
	    touch using_view_for_build_root
	    shift
	    ;;
	-pc-compilation)
	    PC_COMPILATION=$1
	    shift
	    ;;
	*)
	    if echo "$1" | fgrep "-" >/dev/null
		then
		echo "$0: Unsupported option <$1>"
		Usage
	    fi
	    break
    esac
done


# set TEST_PROJECT
SetTestProjectArg

# set BUILD_ROOT and HOST_BIN_PATH
SetHostAndBinPath "fusion" $STB_TARGET $TEST_PROJECT_EXTENTION

if [ $CLEAN == "y" ] ; then
    # in case of clean build, also start with a a clean env.
    # Moving back to the stream cs will trigger the change env script
    cleartool setcs -stream
    rm -rf $BUILD_ROOT

    echo cleartool setcs -stream
    echo rm -rf $BUILD_ROOT

    exit 0
fi

USE_TIME=time

if [ ! -z "$MS_MSL_STREAM" ] ; then
    BFC_MS_MSL_STREAM="-cfg-stream $MS_MSL_STREAM"
fi

if [ ! -z "$MS_MSL_AVDS" ] ; then
    BFC_MS_MSL_AVDS="-cfg-avds $MS_MSL_AVDS"
fi

if [ ! -z $PC_COMPILATION ] ; then
    RUNMAKE_ARGS="$RUNMAKE_ARGS PC_COMPILATION=true"
    RUNMAKE_ARGS="$RUNMAKE_ARGS MS_DEBUG_LEVEL=full"
fi

echo "params: EXPECTED_ENV=$ENV, MSL_RELEASE=$MSL_RELEASE, BUILD_TYPE=$BUILD_TYPE, STB_TYPE=$STB_TYPE, ENDIAN=$ENDIAN"
echo "RUNMAKE_ARGS=$RUNMAKE_ARGS"

   
# check current environment and if it's not the same as the expected - change it
source $SCRIPTS_DIR/change_env_if_needed.sh $ENV

 
# cd into the build dir
if [ -z $PC_COMPILATION ] ; then
    echo cd $VOBS_DIR/CMS_INTEGRATION/msa/build
    cd $VOBS_DIR/CMS_INTEGRATION/msa/build
else
    echo cd $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/build
    cd $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/build
fi

if [ "$RUN_PROLOG" == "true" ] ; then
    RunProLog
fi

echo $USE_TIME ./makecomponent.sh -kwf ~/kw.msm.conf -k=CRITICAL -b $BUILD_ROOT -p $STB_TARGET -e \"--copy-automation --ms-cunit --python --cfg_stream=$MS_MSL_STREAM --cfg_avds=$MS_MSL_AVDS NDS_BUILD_TYPE_DEFAULT=$BUILD_TYPE MS_TEST_HOOKS_ENABLED=true $RUNMAKE_ARGS\"  | grep -v -i "\-ar\|platform.mk\|common.mk\|library.mk\|libraries.mk\|submake\|\.o$\|\.o'$\|mkdir" | sed 's|.*gcc.*/\(.*\.c\) .*|Compiling: \1|g' | sed 's|.*g++.*/\(.*\.cpp\) .*|Compiling: \1|g'

# DO NOT use exec_print since PIPESTATUS will not be valid afterwards
$USE_TIME ./makecomponent.sh -kwf ~/kw.msm.conf -k=CRITICAL -b $BUILD_ROOT -p $STB_TARGET -e "--copy-automation --ms-cunit --python --cfg_stream=$MS_MSL_STREAM --cfg_avds=$MS_MSL_AVDS NDS_BUILD_TYPE_DEFAULT=$BUILD_TYPE MS_TEST_HOOKS_ENABLED=true $RUNMAKE_ARGS"   | grep -v -i "\-ar\|platform.mk\|common.mk\|library.mk\|libraries.mk\|submake\|\.o$\|\.o'$\|mkdir" | sed 's|.*gcc.*/\(.*\.c\) .*|Compiling: \1|g' | sed 's|.*g++.*/\(.*\.cpp\) .*|Compiling: \1|g'

make_result=${PIPESTATUS[0]}
if [ $make_result == 0 ] ; then
    if [ "$BUILD_TYPE" == "release" ] ; then
#check that the KW has true failures.
	KLOCKWORK_RESULTS_DIR=$HOST_BIN_PATH/../../../../KW/klocwork
	echo "Starting KW-results analysis..."
	echo $KLOCKWORK_RESULTS_DIR
	if [ -f $KLOCKWORK_RESULTS_DIR/kwresults.txt ] ; then
	    echo "KW results found. checking for new critical errors..."
	#removing already-deferred errors from the total count
	    cat $KLOCKWORK_RESULTS_DIR/kwresults.txt | grep -v DoSend | grep -v DoRecv | grep -v BuildAndSendChunkedHTTPLengthAndExtentions | grep -v HandleAsyncSendInfoAndClose | grep -v ConvertLineToNetworkHeader > $KLOCKWORK_RESULTS_DIR/a.txt
	    NUM_CRITICALS=`egrep -c "Media_Streamer/generic/(inc|src).*;Critical;" $KLOCKWORK_RESULTS_DIR/a.txt`
	    if [ $NUM_CRITICALS -gt 0 ] ; then
		echo "Found $NUM_CRITICALS new critical KW errors:"
		egrep "Media_Streamer/generic/(inc|src).*;Critical;" $KLOCKWORK_RESULTS_DIR/a.txt
		exit 1
	    else
		echo "No new critical KW errors were found"
	    fi
	else
	    echo "KW results were not created. Ignoring."
	fi    
    fi
fi

if [ $CLEAN == "n" ] && [ $make_result == 0 ] ; then
    exec_print "/bin/rm -f $HOST_BIN_PATH/MW_Process_real"
    if [ "$RUN_EPILOG" == "true" ] ; then
	RunEpiLog
    fi
fi

COPY_DRIVERS_AND_KERNEL="false"
if [ "$STB_TYPE" == "groveland" ] || [ "$STB_TYPE" == "pace7335" ] || [ "$STB_TYPE" == "darwin-ams" ] ; then
    COPY_DRIVERS_AND_KERNEL="true"
fi

if [ $COPY_DRIVERS_AND_KERNEL == "true" ] ; then
    copy_drivers_and_kernel_from_current_view.sh $STB_TYPE $HOST_BIN_PATH
fi

if [ ! -z $PC_COMPILATION ] ; then
	#copy config files, for pc_compilation. for now it is hard-coded for XSI_PC
	cp $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/config_files/MS.CFG.XSI_PC /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/XSI_PC/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/MS.CFG
	cp $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/build/config_files/systemcommon.cfg /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/XSI_PC/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/systemcommon.cfg
	cp $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/tests/mdiStream1.mdi /mnt/ms/stb_storage/7401_fs/build/$USER/cunit/XSI_PC/NDS_INTEL_X86_NATIVE/LittleEndian/fs/NDS/bin/mdiStream1.mdi
	cp $VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/dunash/tests/*.fs /tmp/
fi 

# exit and return error code.
exit $make_result
