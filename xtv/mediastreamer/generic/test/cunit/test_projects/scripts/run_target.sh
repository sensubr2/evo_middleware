#!/bin/bash

NO_LOG=0

if [ "$1" = "no_log" ] ; then
    NO_LOG=1
    shift
fi

CDI_TRACKER_OPT=""
if [ "$CDI_TRACKER" = "yes" ]; then
    CDI_TRACKER_OPT="WITH_CDI_TRACKER"
fi

# determine alive file. Add run id in case we have multiple clients (slaves) running the 
# same test project (within a multi test project)
KEEP_ALIVE_FILE=$PROCESS_NAME.is_alive
keep_alive_path="$TARGET_STB_RUN_OUTPUT_PATH/$KEEP_ALIVE_FILE"

log_path="$TARGET_STB_RUN_OUTPUT_PATH/$LOG_NAME"


# this script should be piped to the session telnet 
if [ $STB_TYPE != "dbs" ] ; then
sleep 1
echo "root"
fi

FlushInstructions

echo "killall -9 $PROCESS_NAME 2>/dev/null"
echo "killall -9 gdbserver 2>/dev/null"

FlushInstructions

# @todo - why do we need to mount again? it was mounted in init script
#echo "mount 10.63.7.58:/ms/stb_storage/7401_fs/build/$USER/cunit/NDS /NDS"
echo "cd /NDS/bin"
echo "rm -f $log_path"
echo "rm -f ./num_failed_tests"
echo "ulimit -c unlimited"
echo "chmod 777 ."
echo "touch $keep_alive_path"
echo "chmod 777 $keep_alive_path"

echo "export ROOT=$ROOT_PATH"

# added for Dynamic hd layout setup
echo "run_target.sh: STB_MSL_STREAM_CFG=${STB_MSL_STREAM_CFG}"
if [[ "${STB_MSL_STREAM_CFG}" = *DDYN* ]]; then 
    echo "echo \"Copying MSL hard drive layout as needed.. May take some time if files not there yet.\""
    SOURCE_DIR=/ms/proactive/streams/ilya_samples/BSkyB/recordings/hard_drive/${STB_MSL_STREAM_CFG} # meanwhile the xtvfs_copy compiled for BE mips will also be there    
    echo "mkdir /mnt/src "
    echo "mount -t nfs -o nolock,rw 10.63.7.58:${SOURCE_DIR} /mnt/src "
    echo "cat /mnt/src/setup.sh > /setup.sh " 
    echo "umount /mnt/src "
    echo "chmod 777 /setup.sh"
fi

if [ "$MW_TYPE" = "fusion" ] ; then 
    echo "iptables -F" 
    echo "cd /NDS/ "    
    
    echo "umount /dev/sda1"
    echo "umount /dev/sda2"
    
    if [ "$format" = 1 ] ; then
	echo "rm -f $FORMAT_DONE_SIGNAL_FILE_ON_TARGET"
	#echo "/host/unified_startup.sh . /host FORMAT NORUN"
	FlushInstructions	
    fi
    
    echo "cp /host/fs/NDS/bin/slaves_ips.cfg /NDS/bin/."
    if [ "$GDB" != "yes" ] ; then
	echo "/host/fs/NDS/bin/monitor_process.sh $PROCESS_NAME $keep_alive_path 120 &"         
    fi
    if [ $NO_LOG -eq 0 ] ; then
	echo "/host/scripts/start.sh CUNIT=$group $CDI_TRACKER_OPT | tee $log_path | grep ' mscunit ' "
    else
	echo "/host/scripts/start.sh CUNIT=$group $CDI_TRACKER_OPT"
    fi   

else #in mor
    echo export CUNIT=$group

    if [ "$format" = 1 ] ; then
	echo ""$BUILD_OUTPUT_PATH"/tools/format"
    fi
    if [ "$GDB" = "yes" ] ; then
	if [ $NO_LOG -eq 0 ] ; then
	    echo "gdbserver x:6666 ./$PROCESS_NAME | tee $log_path | grep ' mscunit ' "
	else
	    echo "gdbserver x:6666 ./$PROCESS_NAME"
	fi
    else
 	# allow time for the process to launch. Also if format is requested, we should allow time 
        # for the format to complete as well. Otherwise, the monitor process will release the lock file 
        # too early causing run_cunit.sh to exit.    
	echo "./monitor_process.sh ./$PROCESS_NAME $keep_alive_path 90 &"

	if [ $NO_LOG -eq 0 ] ; then
	    echo "./$PROCESS_NAME | tee $log_path | grep ' mscunit ' "
	else
	    echo "./$PROCESS_NAME"
	fi
    fi
fi

# wait for "is alive" file to be created. Note that FlushInstructions cannot be used in this case because "start.sh" and
# process running in MOR run in the foreground and this line will not be reached.
sleep 5

# sleep till is_alive file is removed by monitor_process launched above 
#(Note that -f option to check if file exists is not good enough since NFS caching can return wrong results)
while [ ! -z "`ls ${HOST_STB_RUN_OUTPUT_PATH}/${STB_IP} | grep ${KEEP_ALIVE_FILE}$`" ] ; do
	sleep 1;
done

# make core file readable if there are any
echo "chmod +r core.*"

sleep 5

# wait for final chmod command to complete before closing telnet
# FlushInstructions

