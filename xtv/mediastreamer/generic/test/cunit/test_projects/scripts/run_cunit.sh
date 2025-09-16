#!/bin/bash

VOBS_DIR=`pwd | sed 's|\(.*/vobs\).*|\1|g'`
CUNIT_DIR=$VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/cunit
SCRIPTS_DIR=$CUNIT_DIR/test_projects/scripts

# Contains values of MSL_RELEASE, BUILD_TYPE, STB_TYPE, ENDIAN
source proj_params

source $SCRIPTS_DIR/common.sh
source $SCRIPTS_DIR/run_cunit_funcs.sh
source $SCRIPTS_DIR/lock_funcs.sh

Usage()
{
 echo -e "Usage: $0 -mw <mor|fusion> [-group <test_group>] [-same] [-cdi-tracker] [-gdb] [-gui] [-lock-only] [-do-not-release] [-release-only] [-stb-id num] [-run-id num] [-reboot <1|0>] [-init <1|0>] [-format <1|0>] [-log <1|0>] [-print-prefix prefix] [-py-tests <file_name>]"
    
    echo -e "  Options for users:"
    echo -e "    -same\t\tUse same options as in last run of the script"
    echo -e "    -cdi-tracker\t\tEnables cdi tracker debug in the log"
    echo -e "    -gdb\t\tWill run the test under gdbserver. Wait for it to launch and then connect with the correct gdb"
    echo -e "    -gui\t\tWill enter interactive mode (accepting soap calls). You can connect with the interactive GUI"
    echo -e "  Options for usage by automation scripts (i.e. auto_run) - users should do not use them:"
    echo -e "    -lock-only\t\twill only find an STB and exit without releasing them. Details of the locked an STB are printed"
    echo -e "    -do-not-release\t\twill run the tests but will not release the STB when done. Should be used with -stb-id"
    echo -e "    -release-only\t\twill only release the STB. Should be used -stb-id"
    echo -e "    -stb-id\t\tEnforces the script to use a specific STB id (index in stb_map.sh)"
    echo -e "    -run-id\t\tWill make sure all files generated will have a speicific id added to the file name. "
    echo -e "            \t\tThis is needed to ensure there are no clashes between multiple runs of this test project."
    echo -e "            \t\tMultiple runs can happen when using multi platform test projects"
    echo -e "            \t\tThe keep alive and sync files will be named with the run id."
    echo -e "            \t\tAlso the core files and reports will be saved to a directory with the run-id"
    echo -e "    -reboot\t\tForces to reboot or not. The script will not ask the user."
    echo -e "    -init\t\tForces to init or not. The script will not ask the user."
    echo -e "    -format\t\tForces to format or not. The script will not ask the user."
    echo -e "    -log\t\tForces to log or not. The script will not ask the user."
    echo -e "    -print-prefix\tWill add the following string to any print from the script"
    echo -e "    -py-tests\tWill run the python tests specified in the given file"
    exit 1
}

# will run FinishRun on Ctrl-C or kill
trap 'CleanRunCunit' SIGINT SIGKILL

if [ -z "$SILENT_MODE" ] ; then
    SILENT_MODE=0
fi

#check is silent run mode is on
if [ -z "$SILENT_RUN" ] ; then
    SILENT_RUN=0
fi

SAME=no
CDI_TRACKER=no
LOCK_ONLY=no

# take in parameters
while [ $# -gt 0 ] ; do
    case $1 in
	-mw)
	    shift
	    MW_TYPE=$1
	    shift
	    ;;
	-group)
	    shift
	    if [ ! -z $TEST_GROUP ] && [ "$TEST_GROUP" != $1 ] ; then
		echo "$PRINT_PREFIX Overriding $TEST_GROUP which was defined in proj_params to $1"
	    fi
	    TEST_GROUP=$1
	    shift
	    ;;
	-gui)
	    shift
	    GUI="yes"
	    ;;
	-same)
	    SAME=yes
	    shift
	    ;;
	-cdi-tracker)
	    CDI_TRACKER=yes
	    shift
	    ;;
	-gdb)
	    GDB=yes
	    shift
	    ;;
	-lock-only)
	    LOCK_ONLY=yes
	    shift
	    ;;
	-do-not-release)
	    DO_NOT_RELEASE=yes
	    shift
	    ;;
	-release-only)
	    RELEASE_ONLY=yes
	    shift
	    ;;
	-stb-id)
	    shift
	    STB_ID=$1
	    shift
	    ;;
	-run-id)
	    shift
	    RUN_ID=$1	    
	    shift
	    ;;	
 	-reboot)
	    shift
	    reboot=$1	    
	    shift
	    ;;
	-init)
	    shift
	    init=$1	    
	    shift
	    ;;
	-format)
	    shift
	    format=$1	    
	    shift
	    ;;
	-log)
	    shift
	    log=$1	    
	    shift
	    ;;
	-print-prefix)
	    shift
	    PRINT_PREFIX=$1  
	    shift
	    ;;
	-view-build-root)
	    TEST_PROJECT_EXTENTION=`cleartool lsview -short -cview`
	    shift
	    ;;
	-py-tests)
            shift
	    py_tests_file=$1
	    shift
            ;;
	*)
	    if echo "$PRINT_PREFIX $1" | fgrep "-" >/dev/null
		then
		echo "$PRINT_PREFIX $0 Unsupported option <$1>"
		exit 1
	    fi
	    break
    esac
done

# read the specific python test to run
if [ ! -z "$py_tests_file" ] ; then
    py_tests=`cat $py_tests_file`
fi

if [ -f using_view_for_build_root ] && [ -z $TEST_PROJECT_EXTENTION ] ; then
	ReadYOrN "Warning: you have built from this view using -view-build-root option and you are running without it. Continue ? " "y"
	if [ $? != 1 ] ; then
	    echo leaving
	    exit 1
	fi
fi

# set TEST_PROJECT
SetTestProjectArg

# set HOST_MNT, HOST_BIN_PATH and TARGET_BIN_PATH
SetHostAndBinPath $MW_TYPE $STB_TARGET $TEST_PROJECT_EXTENTION

if [ ! -d $HOST_BIN_PATH ] ; then 
    echo "Error: $HOST_BIN_PATH does not exist. Did you finish a build? Are you cleaning in the background?"
    exit 1
fi

if [ -z `echo $BUILD_TYPE | grep "^debug$\|^release$"` ] ; then
    echo "$PRINT_PREFIX Error: Build type '$BUILD_TYPE' is not valid"
    Usage
fi

if [ -z `echo $STB_TYPE | grep "^pace7335$\|^viasat_m6$\|^darwin$\|^darwin-ams\|^groveland$\|^dbs\|^canald$"` ] ; then
    echo "$PRINT_PREFIX Error: STB type '$STB_TYPE' is not valid"
    Usage
fi

echo "$PRINT_PREFIX "
echo "$PRINT_PREFIX ***********************************"
PrintWithTime "$PRINT_PREFIX   starting now "
echo "$PRINT_PREFIX   params are MW_TYPE=$MW_TYPE BUILD_TYPE=$BUILD_TYPE STB_TYPE=$STB_TYPE test_group=$TEST_GROUP same=$SAME cdi_tracker=$CDI_TRACKER"
echo "$PRINT_PREFIX   TEST_PROJECT=$TEST_PROJECT"
echo "$PRINT_PREFIX   HOST_MNT=$HOST_MNT"
echo "$PRINT_PREFIX   HOST_BIN_PATH=$HOST_BIN_PATH"
echo "$PRINT_PREFIX   PLATFORM=$PLATFORM"
echo "$PRINT_PREFIX   GDB=$GDB"
echo "$PRINT_PREFIX   GUI=$GUI"
echo "$PRINT_PREFIX ***********************************"
echo "$PRINT_PREFIX "

if [ "$GDB" = "yes" ] ; then
    PrepareToRunWithGdb $HOST_BIN_PATH
else
    PrepareToRunWithoutGdb $HOST_BIN_PATH
fi

#if silent run flag is on - run with hard coded settings
if [ $SILENT_RUN -eq 1 ] ; then
    
    #we dont want to run in interactive mode
    interactive=n
else
    if [ -z "$interactive" ] && [ "$SAME" != "yes" ] ; then
	ReadYOrN "Would you like to run in interactive mode? " "y"
	if [ $? -eq 1 ] ; then
	    interactive=y
	else
	    interactive=n
	fi
    fi
fi

LAST_TIME_SETTINGS_FILE=`pwd`/last_run.settings
if [ "$SAME" = "yes" ] ; then
    if [ ! -e $LAST_TIME_SETTINGS_FILE ] ; then
	echo "$PRINT_PREFIX settings file $LAST_TIME_SETTINGS_FILE not found"
	exit
    fi
    source $LAST_TIME_SETTINGS_FILE
else
    /bin/rm -f $LAST_TIME_SETTINGS_FILE
fi

if [ "$RELEASE_ONLY" = "yes" ] ; then
    if [ -z "$STB_ID" ] ; then
	echo "ERROR - release only should only be called if locked for specific stb id"
    else
	# need to get the STB_IP from STB_ID, use select_stb.sh for that
	echo "source $SCRIPTS_DIR/select_stb.sh -by-index $STB_ID"
	source $SCRIPTS_DIR/select_stb.sh -by-index $STB_ID
	ReleaseLock
    fi
    exit 0
fi

# in non interactive mode and we don't have to use a specific STB - search for one and lock it.
if [ "$interactive" = "n" ] && [ -z "$STB_ID" ] ; then    
    WAIT_LOCK_FOREVER=1
    FindAndLockSTB
else #interactive
    if [ ! -z "$STB_ID" ] ; then # We have the STB_ID by loading the last settings file (same) or from -stb-id
	echo "source $SCRIPTS_DIR/select_stb.sh -by-index $STB_ID"
	source $SCRIPTS_DIR/select_stb.sh -by-index $STB_ID
    else # select now.
	source $SCRIPTS_DIR/select_stb.sh -stb-type $STB_TYPE
	# save settings
	echo STB_ID=$STB_INDEX >> $LAST_TIME_SETTINGS_FILE
    fi
    
    LockSTB
    if [ "$TOOK_OWNERSHIP" = "false" ] ; then
	echo "$PRINT_PREFIX "
	echo "$PRINT_PREFIX Error: Cannot continue without taking ownership on STB"
	echo "$PRINT_PREFIX "
	exit 1
    fi
fi

if [ "$LOCK_ONLY" = "yes" ] ; then
    ################################################################
    # DO NOT CHANGE SYNTAX OF FOLLOWING - This is parsed by auto_run
    echo "lock-ip-params: $STB_IP"
    echo "lock-id-params: -stb-id $STB_INDEX"    
    ################################################################

    # Don't release the lock. otherwise there's a race condition and another test project or another user may win the STB.
    exit 0
fi

COPY_DRIVERS_AND_KERNEL="false"
if [ "$STB_TYPE" == "groveland" ] || [ "$STB_TYPE" == "pace7335" ] || [ "$STB_TYPE" == "darwin-ams" ] ; then
    COPY_DRIVERS_AND_KERNEL="true"
fi

if [ $COPY_DRIVERS_AND_KERNEL == "true" ] ; then
    KERNEL_AND_DRIVERS_VERSION_FILE=kernel_and_drivers_version.txt
    if [ ! -f $HOST_BIN_PATH/$KERNEL_AND_DRIVERS_VERSION_FILE ] ; then
	echo "ERROR: $HOST_BIN_PATH/$KERNEL_AND_DRIVERS_VERSION_FILE is missing - check your compilation"
	exit -1
    fi
    kernel_and_drivers_version=`cat $HOST_BIN_PATH/$KERNEL_AND_DRIVERS_VERSION_FILE`

    if [ $STB_DRIVER != "default" ] ; then
	kernel_and_drivers_version=$STB_DRIVER
    fi
    ip_last_byte=`echo $STB_IP | awk -F '.' '{print $4}'`
   
    # at this stage in the script, the $STB_IP has been determined.

    if [ "$STB_TYPE" == "groveland" ] ; then  
    # Sets the link to the correct root fs.
	rootfs_path=/mnt/nfs/ms_groveland/RootFSAndBzImage/$kernel_and_drivers_version/RootFs/
	bzimage_path_tftp=/tftpboot/ird-kernels/MediaStreamer/groveland/bzImageByVersion/$kernel_and_drivers_version/bzImage
	echo "groveland RootFs version $kernel_and_drivers_version"
    
	if [ ! -d $rootfs_path ] ; then
	        echo "$0: Error: $rootfs_path does not exist"
		    exit 1
		    fi

	if [ ! -f $bzimage_path_tftp ] ; then
	        echo "$0: Error: $bzimage_path_tftp does not exist"
		    exit 1
		    fi

	rm -f /mnt/nfs/ms_groveland/rootfs$ip_last_byte
	rm -f /tftpboot/ird-kernels/MediaStreamer/groveland/STB${ip_last_byte}/bzImage

	ln -s $rootfs_path /mnt/nfs/ms_groveland/rootfs$ip_last_byte

	# using cp and not ln for tftp because some tftp implementations do not suppor symbolic links.
	# On 14/12/2011 the implementation for leon did NOT support symlinks on tftp
	mkdir -p /tftpboot/ird-kernels/MediaStreamer/groveland/STB${ip_last_byte}
	cp $bzimage_path_tftp /tftpboot/ird-kernels/MediaStreamer/groveland/STB${ip_last_byte}/bzImage
    elif [ "$STB_TYPE" == "pace7335" ] ; then 
	vmlinuz_path_tftp=/tftpboot/ird-kernels/MediaStreamer/GPVR/vmlinuzByVersion/$kernel_and_drivers_version/vmlinuz
	echo "GPVR vmlinuz version $kernel_and_drivers_version"
    
	if [ ! -f $vmlinuz_path_tftp ] ; then
	        echo "$0: Error: $vmlinuz_path_tftp does not exist"
		    exit 1
		    fi

	rm -f /tftpboot/ird-kernels/MediaStreamer/GPVR/STB${ip_last_byte}/vmlinuz

	# using cp and not ln for tftp because some tftp implementations do not suppor symbolic links.
	# On 14/12/2011 the implementation for leon did NOT support symlinks on tftp
	mkdir -p /tftpboot/ird-kernels/MediaStreamer/GPVR/STB${ip_last_byte}/
	cp $vmlinuz_path_tftp /tftpboot/ird-kernels/MediaStreamer/GPVR/STB${ip_last_byte}/vmlinuz
    elif [ "$STB_TYPE" == "darwin-ams" ] ; then
	vmlinuz_path_tftp=/tftpboot/ird-kernels/MediaStreamer/darwin_amstrad/vmlinuzByVersion/$kernel_and_drivers_version/vmlinuz_console
	echo "darwin-ams vmlinuz version $kernel_and_drivers_version"
	
	if [ ! -f $vmlinuz_path_tftp ] ; then
	    echo "$0: Error: $vmlinuz_path_tftp does not exist"
	    exit 1
	fi
	
	rm -f /tftpboot/ird-kernels/MediaStreamer/darwin_amstrad/STB${ip_last_byte}/vmlinuz_console
	
        # using cp and not ln for tftp because some tftp implementations do not suppor symbolic links.
        # On 14/12/2011 the implementation for leon did NOT support symlinks on tftp
	mkdir -p /tftpboot/ird-kernels/MediaStreamer/darwin_amstrad/STB${ip_last_byte}
	cp $vmlinuz_path_tftp /tftpboot/ird-kernels/MediaStreamer/darwin_amstrad/STB${ip_last_byte}/vmlinuz_console
    elif [ "$STB_TYPE" == "canald" ] ; then
	vmlinuz_path_tftp=/tftpboot/ird-kernels/MediaStreamer/canald/vmlinuzByVersion/$kernel_and_drivers_version/vmlinuz
	echo "canald vmlinuz version $kernel_and_drivers_version"
	
	if [ ! -f $vmlinuz_path_tftp ] ; then
	    echo "$0: Error: $vmlinuz_path_tftp does not exist"
	    exit 1
	fi
	
	rm -f /tftpboot/ird-kernels/MediaStreamer/canald/STB${ip_last_byte}/vmlinuz

	mkdir -p /tftpboot/ird-kernels/MediaStreamer/canald/STB${ip_last_byte}
	cp $vmlinuz_path_tftp /tftpboot/ird-kernels/MediaStreamer/canald/STB${ip_last_byte}/vmlinuz
    fi
fi

echo "STB_MSL_STREAM_CFG=${STB_MSL_STREAM_CFG}"
if [ "$STB_MSL_STREAM_CFG" != "default" ] ; then 
    set -x
    # hadar todo - all comments
    #/bin/cp -f /users/ms/msl_stream_configs/msl_streams_$STB_MSL_STREAM_CFG.cfg $HOST_BIN_PATH/../config.override/msl_streams.cfg 
    #/bin/cp -f /users/ms/msl_stream_configs/msl_streams_$STB_MSL_STREAM_CFG.cfg $HOST_BIN_PATH/../config.base/msl_streams.cfg
    /bin/cp -f /users/ms/msl_stream_configs/msl_streams_$STB_MSL_STREAM_CFG.cfg $HOST_BIN_PATH/../config.MSL/msl_streams.cfg
    # copy msl_subst.cfg for that configuration if file exists 
    if [ -e /users/ms/msl_stream_configs/msl_subst_$STB_MSL_STREAM_CFG.cfg ] ; then
    #if [ -e /users/ms/msl_stream_configs/msl_streams_$STB_MSL_STREAM_CFG.cfg ] ; then
	/bin/cp -f /users/ms/msl_stream_configs/msl_subst_$STB_MSL_STREAM_CFG.cfg $HOST_BIN_PATH/../config.MSL/msl_subst.cfg
	#/bin/cp -f /users/ms/msl_stream_configs/msl_subst_$STB_MSL_STREAM_CFG.cfg $HOST_BIN_PATH/../config.override/msl_subst.cfg
	#/bin/cp -f /users/ms/msl_stream_configs/msl_subst_$STB_MSL_STREAM_CFG.cfg $HOST_BIN_PATH/../config.base/msl_subst.cfg
    fi
    if [[ "${STB_MSL_STREAM_CFG}" == *DDYN* ]]; then # just like that, surpise no hyphens 
	echo "Overiding MSL streams configuration with /users/ms/msl_streams_configs/msl_streams_$STB_MSL_STREAM_CFG.cfg"
	SOURCE_DIR=/mnt/ms/proactive/streams/ilya_samples/BSkyB/recordings/hard_drive/${STB_MSL_STREAM_CFG} # same at run_target.sh, don't alter alone
	/bin/cp -f /users/ms/msl_stream_configs/msl_subst_$STB_MSL_STREAM_CFG.cfg $SOURCE_DIR/msl_subst.cfg
	/bin/cp -f $HOST_BIN_PATH/../../../drivers/xtvfs.ko $SOURCE_DIR # note there should also be a xtvfs_copy MIPS BE binary at SOURCE_DIR as we don't compile it each time
	/bin/cp -f $SOURCE_DIR/ms_test_main_rec_list.cfg $HOST_BIN_PATH/../config.base/ms_test_main_rec_list.cfg # a list of main recordings maintained separately
    fi
    set +x
fi

if [ "$STB_TYPE" == "groveland" ] ; then
    /bin/cp -f /users/ms/cunit_testing/firewall.sh $HOST_BIN_PATH/../../../drivers/firewall.sh
    echo "Overiding firewall.sh"
fi

echo "$PRINT_PREFIX Using STB $STB_IP for $TEST_PROJECT"

if [ "$MW_TYPE" == "fusion" ] ; then
    PROCESS_NAME=MW_Process
elif [ "$MW_TYPE" == "mor" ] ; then
    if [ "$STB_TYPE" == "dbs" ] ; then
	PROCESS_NAME=mor_harmg4_EVOLUTION
    else
    PROCESS_NAME=mediastreamer_process
    fi
else
    echo "$PRINT_PREFIX Error: MW type $MW_TYPE not supported yet..."
    exit 1
fi
#echo "$PRINT_PREFIX PROCESS_NAME=$PROCESS_NAME"
export PROCESS_NAME=$PROCESS_NAME

#in mor - check if decktek computers are working
if [ "$MW_TYPE" == "mor" ] ; then
    echo "$PRINT_PREFIX Checking that decteks are working..."
    ping -c 1 ms-win >/dev/null  
    mswin=$?
    ping -c 1 mpegtools >/dev/null  
    mpegtools=$?
    if [ $mswin -ne 0 ] || [ $mswin -ne 0 ] ; then
       echo "$PRINT_PREFIX Dectek computers are not working - ping failed. exit 1"
       if [ $mswin -ne 0 ] ; then
	   echo "$PRINT_PREFIX ms-win is not responding to ping."
       fi
       if [ $mpegtools -ne 0 ] ; then
	   echo "$PRINT_PREFIX mpegtools is not responding to ping."
       fi
       exit 1
    else
	echo "$PRINT_PREFIX decteks are responding"
    fi	

    cd $VOBS_DIR/MHC_BUILD/MHC_BuildTree
fi

# if we are interactive, not using the GUI and no specific python test was chosen- select a test to run.
if [ "$interactive" = "y" ] && [ "$GUI" != "yes" ] && [ -z "$py_tests" ]; then
    ListOptions 
    group=`echo $selected_group | sed 's|.*/\(groups/.*\)|\1|g'`
    echo last_time_chosen_group=$group >> $LAST_TIME_SETTINGS_FILE
elif [ "$SAME" = "yes" ] ; then
    group=$last_time_chosen_group
elif [ "$GUI" = "yes" ] ; then
    group="-i"
    echo last_time_chosen_group=$group >> $LAST_TIME_SETTINGS_FILE
elif [ ! -z "$py_tests" ] ; then
    # "group" is not used, instead print the python tests to run
    echo "python tests to run: $py_tests"
else
    if [ ! -f $CUNIT_DIR/$TEST_GROUP ] ; then 
	echo "$PRINT_PREFIX Error: Couldn't find test group $TEST_GROUP"
	Usage
    fi
    # in non interactive the group supplied in the command line is used 
    group=$TEST_GROUP	    
    echo "$PRINT_PREFIX Test group is: \"$group\""
fi


# do rm before preparing STB. Otherwise we'll remove the logs of the running process.
/bin/rm -f $HOST_BIN_PATH/core*
#also remove the last cunit logs
#/bin/rm -f $HOST_BIN_PATH/$CUNIT_FILES_PREFIX*

#also remove the info from last running as we alreay lock the box
mkdir ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/ 2>/dev/null
/bin/rm -f ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/*

# Asks user different options like whether to reboot or not. In non-interactive mode which use defaults.
if [ "$SAME" = "yes" ] ; then
    reboot=$last_time_chosen_reboot
    init=$last_time_chosen_init
    format=$last_time_chosen_format
    log=$last_time_chosen_log    
else
    PrepareSTBOptions
        
    echo last_time_chosen_reboot=$reboot >> $LAST_TIME_SETTINGS_FILE
    echo last_time_chosen_init=$init >> $LAST_TIME_SETTINGS_FILE
    echo last_time_chosen_format=$format >> $LAST_TIME_SETTINGS_FILE
    echo last_time_chosen_log=$log >> $LAST_TIME_SETTINGS_FILE
fi

# do reboot if needed.
if [ $reboot -eq 1 ] ; then
    echo "$PRINT_PREFIX rebooting..."
    source $SCRIPTS_DIR/reboot_stb.sh	
fi

# initialize if needed (always after reboot)
if [ $init -eq 1 ] ; then
    if [ ! $reboot -eq 1 ] ; then
	source $SCRIPTS_DIR/init_stb.sh	
    fi
fi

# copy groups and suites so that the STB will see the updated ones.
/bin/cp -rf $CUNIT_DIR/groups $HOST_BIN_PATH/.
/bin/cp -rf $CUNIT_DIR/suites $HOST_BIN_PATH/.

# copy scripts and configuration files for the STB
/bin/cp -f $CUNIT_DIR/*.sh $HOST_BIN_PATH/.
/bin/cp -f $CUNIT_DIR/*.cfg $HOST_BIN_PATH/.

# check if user wants to see debug at standard output or save log to file (and see only summary in standard output)
if [ $log -eq 0 ] ; then
    LOGGING=no_log
fi

if [ "$MW_TYPE" == "fusion" ] ; then
    INI_FILE_NAME=$HOST_MSL_AUTOMATION_PATH/scripts/tests.ini
    if [ -z "$py_tests" ] ; then
    # no specific test was chosen, run default
	if [ "$GUI" == "yes" ] ; then
	    TESTS="tests/test_MSCUnit.py:MSCUnit_Tests.test_MSCUnit_Init@--params t['group']='$group'"
	else
	    TESTS="tests/test_MSCUnit.py:MSCUnit_Tests.test_MSCUnit_Init@--params t['group']='$group';tests/test_MSCUnit.py:MSCUnit_Tests.test_UTIL_Exit@--params t['exit_code']=5"
	fi
    else
    # run the specific test
	TESTS=$py_tests
    fi
    create_calypso_ini_file
    pushd $HOST_MSL_AUTOMATION_PATH/scripts
    # echo ./run_test2.sh -p $STB_TARGET -l ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP} -m $BUILD_ENDIAN_PATH -i $INI_FILE_NAME  -g $STB_IP &
    exec_print "./run_test2.sh -p $STB_TARGET  -l ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP} -m $BUILD_ENDIAN_PATH -i $INI_FILE_NAME  -g $STB_IP &"
    popd
fi

# run target - will block until tests are done
echo "$PRINT_PREFIX Running target on $STB_IP... time is `date +%H:%M:%S`"
if [ $SILENT_MODE -eq 1 ] ; then 
    source $SCRIPTS_DIR/run_target.sh $LOGGING | telnet $STB_IP 2>/dev/null >/dev/null 
else       
    source $SCRIPTS_DIR/run_target.sh $LOGGING | telnet $STB_IP # 2>/dev/null | grep "mscunit" 
fi

echo "$PRINT_PREFIX Target finsihed. Done! time is `date +%H:%M:%S`"

# Take result status file
if [ -z "$py_tests" ] ; then
    # take results if cunit run
    echo "check status file at ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/$CUNIT_FILES_PREFIX.st"
    result=`tail -5 ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/$CUNIT_FILES_PREFIX.st | grep SUCCESS`
    if [ -z "$result" ] ; then
	IsFailed=1
    else
	IsFailed=0
    fi
else
    #take results of python tests
    chmod 777 ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/summary.txt
    echo "check status file at ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/summary.txt"
    fail=`grep "fail" ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/summary.txt`
    pass=`grep "pass" ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP}/summary.txt`
    if [ -z "$fail" ] && [ ! -z "$pass" ]  ; then
        IsFailed=0
    else
        IsFailed=1
    fi
fi

FinishRun

if [ $IsFailed -eq 1 ] ; then
    echo "$PRINT_PREFIX Tests Failed"
    exit -1
else
    echo "$PRINT_PREFIX Tests succeeded"
    exit 0
fi    

