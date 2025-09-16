#!/bin/sh

# This scripts monitors for core files created by the middleware and
# terminates the test as soon as one is found, to avoid wasting CI
# time. Please do not add anything else to this monitoring script.

# Set this scripts priority to the same as the test default.

/NDS/bin/change_parent_priority 5

# Loop until a core file is detected.

core_path=$1
core_file_found="false"
exit_requested="false"

echo "Started monitoring for core dumps."

while [[ $core_file_found = "false" && $exit_requested = "false" ]]
do
    sleep 10

    echo "MONITOR: for core dump"

	# In the future, we may have multiple exit conditions. For right now, we don't
	for exit_file in `ls $core_path/exit_requested* 2> /dev/null`
	do
		exit_requested="true"
	done

    for core_file in `ls $core_path/core.* 2> /dev/null`
    do
        # Compress the core file and push it back to the host.
	# core file found, sleep 10 more seconds to ensure it is finished being written
	echo "found core dump $core_file"
	ls -lsa $core_file
	sleep 15
	# echo "compressing $core_file"
	# gzip $core_file
	
	# JAS note -- CI will compress the file for archiving, and
	# since it is already on host we can save a lot of IO if we
	# don't bother compressing it from the STB
	echo "waiting 15 seconds to ensure dump is complete"
	ls -lsa $core_file
	echo  "mv $core_file /host/fs/NDS/results"
	mv $core_file /host/fs/NDS/results
	echo "mv rc: $? : chmodding..."
	chmod 777 /host/fs/NDS/results/`basename $core_file`
	echo "chmod rc: $? "
	core_file_found="true"

	IP_ADDR="0.0.0.0"
	for IFCONFIG_PATH in /bin/ /sbin/ /usr/bin/ /usr/sbin/
	do
		if [ -x ${IFCONFIG_PATH}/ifconfig ]
		then
			IP_ADDR=`${IFCONFIG_PATH}/ifconfig | grep "inet addr" | head -n 1 | cut -d":" -f2 | cut -d" " -f1`
		fi
	done

	# Instead of copying the root FS, we'll create a tar file (I don't want to waste CPU on gzip). MSCQ1088933 notwithstanding, CI now renames everything
	# Some busybox tars don't accept -cvf but want the -f to be distinct.
	tar -cv -f /host/fs/NDS/results/rootfs.${IP_ADDR}.tar /lib /usr/lib /NDS/lib /NDS/python/lib
	echo "tar rc: $? "

	chmod 666 /host/fs/NDS/results/rootfs.${IP_ADDR}.tar
	echo "chmod rc: $? "

    done
done

# Kill any remaining processes. At least one (probably two, since SCD waits on its children) will already be dead
for PROCESS in `cat /NDS/config/sysinit.cfg | grep NAME | cut -d"=" -f2 | sed "s/\"//g"`
do
	echo Killing $PROCESS...
	killall $PROCESS
done

if [ $core_file_found = "true" ]
then
	# Report the failure (CI will power-cycle the STB as soon as it
	# sees "CI_CHECKPOINT POST PROCESSING COMPLETE".

	echo "***WARNING: CORE FILE PRODUCED IN LAST TEST RUN.***"
	echo "CI_CHECKPOINT CORE DUMPED"
	echo "CI_CHECKPOINT POST PROCESSING COMPLETE"
fi
# End of file.
