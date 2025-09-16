#!/bin/sh
export PS4='+ $(date +"%s.%N") '
echo "File info:"
set -x
stat ${PWD}/${BASH_SOURCE[0]}

# This script supports dynamically creating and killing a nc listener, but it's currently commented out by #NC.

#===========================================  CI interface  ===========================================================================
NumOfArgs=5
if [[ $# -ne $NumOfArgs ]];then
	set +x
	echo ""
	echo "Error: Invalid Argument Count ($# instead of $NumOfArgs):"
	for i in `seq 1 $#`;do
		echo -n "$i)"
		cut -d' ' -f$i <<< $@
	done
	echo "Usage: `basename $0` <stb ip> <output dir> <view_root> <nfs mount point> <ini file>"
	echo ""
	exit 1
fi

STB_IP=$1
LOG_DEST_DIR=$2
VIEW_ROOT=$3
MOUNT_POINT=$4
INI_FILE=$5

# ${NDS_PLATFORM}/${NDS_PLATFORM_ENDIAN}
MOUNT_TO_BUILDROOT="../../"
# Edit INI_FILE to be a full path to the build root. This will work with either a relative or an absolute path
INI_FILE=`echo ${INI_FILE} | sed "s#^.*CMS_INTEGRATION/msa/build/integration/msl/CI/#${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/#"`
echo "INI_FILE is ${INI_FILE}"

test ! -d $LOG_DEST_DIR && echo "Error!! failed to find directory: $LOG_DEST_DIR" && exit 1

#===========================================  functions  ===========================================================================
# Taken from DMS's make_scenario.sh
get_value()
{
    _ini_file=$1
    _section="$2"
    _keyword="$3"
    _value_name="$4"
    # The 7401 version of sed doesn't support \t and \r so use tr instead
    _line=`tr -d '\r' < $_ini_file |
           tr -d '\t' |
           sed -e 's/^[ ][ ]*//
                   s/[ ][ ]*$//' |
           awk '/^#/ {next}
                /\[.*\]/ {section=$1}
                (section != "['$_section']") {next}
                {printf("%s\n",$0)}' |
           grep "^$_keyword="`
    _value=`echo $_line | sed "s/${_keyword}[ ]*=[ ]*//"`

    eval "$_value_name=\"$_value\""
}
#===========================================   main  ========================================================
#load ata_analyzer value from INI_FILE and assign it to ATA
	#this is for parsing performance test results
get_value $INI_FILE MSL_TEST ata_analyzer ATA
test -z $ATA && echo "Not using ATA Analyzer!" || echo "\$ATA=$ATA"

VIEW_SCRIPTS=${MOUNT_POINT}/${MOUNT_TO_BUILDROOT}/automation/scripts

# Sleep for 5 seconds before killing labrat. On some platforms (specifically, skpd SP HN), this script was being called as soon as the magic stream was found, before Labrat had finished!
sleep 5

#kill every labrat client trying to reach the current stb
echo "Calling kill_labrat_per_ip.sh..."
sh -x $VIEW_SCRIPTS/kill_labrat_per_ip.sh $STB_IP

#kill netcat's parent process group 
#NC NETCAT_PID=`cat $LOG_DEST_DIR/netcat_pid.txt` && pkill -TERM -P $NETCAT_PID
#delete $NETCAT_PID from pid.txt (so other proccesses won't get the free pid number and get killed because of pid.txt later)
#NC perl -p -i -e "s/$NETCAT_PID//g" $LOG_DEST_DIR/pid.txt

#get back old diagctl.cfg if exists
if [ -f $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak ];then
	mv -f $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg.bak $MOUNT_POINT/fs/NDS/config.override/diagctl.cfg
fi

# Copy the CDI Tracker files from the STB [stored at the root of the mount point]
if ls $MOUNT_POINT/cdit_log.* > /dev/null 2>/dev/null ; then
	echo "Copying CDI Tracker files:"
	cp $MOUNT_POINT/cdit_log.* $LOG_DEST_DIR/
else
	echo "No CDI Tracker files to copy"
fi

# Rename CDI Tracker files to not end in the PID, if necessary [CI only shows .txt, .xml, and a few others]
for CDIT_FILE in $LOG_DEST_DIR/cdit_log*[0-9]
do
	CDIT_FILE_NEW=`echo ${CDIT_FILE} | sed "s/.txt//"`.txt
	echo "Renaming ${CDIT_FILE} to ${CDIT_FILE_NEW}"
	mv ${CDIT_FILE} ${CDIT_FILE_NEW}
done

if ls $MOUNT_POINT/fs/NDS/results/core* > /dev/null 2>/dev/null ; then
	echo "Core dump found; extracting backtraces"
	for core in $MOUNT_POINT/fs/NDS/results/core*
	do
		# Use "file" to determine which architecture the core came from. In theory, we could also save the process name here, but sometimes it doesn't work, whereas GDB [see below] can always get the name
		file $core
		if file $core | grep -q 86; then
			GDB=$MOUNT_POINT/$MOUNT_TO_BUILDROOT/automation/gdb/intel-gdb
		fi
		if file $core | grep -q MIPS; then
			# We check for mips vs mipsel (and have distinct versions), but it seems like they're really interchangeable. We could save ~5MB by not copying both
			if file $core | grep -q LSB; then
				GDB=$MOUNT_POINT/$MOUNT_TO_BUILDROOT/automation/gdb/mipsel-gdb
			else
				GDB=$MOUNT_POINT/$MOUNT_TO_BUILDROOT/automation/gdb/mips-gdb
			fi
		fi

		echo "\$GDB is $GDB"
		
		if [[ $GDB ]]; then
			PROCESS=`$GDB --core $core -ex q | grep generated | sed 's/^.* \([^ ]*_Process\).*$/\1/ig'`
			echo "Process was $PROCESS"
			# Save the full backtrace in the output path
			mkdir $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP
			cd $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP			
			# Sometimes the file is named rootfs.$STB_IP_slave1_${scenarios_running}.tar or something else
			tar xf ../rootfs.$STB_IP*.tar
			find $MOUNT_POINT/fs/NDS/results/
			$GDB -ex "set solib-search-path $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP" -ex "set solib-absolute-prefix $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP" -ex "file $MOUNT_POINT/unstripped_processes/$PROCESS" -ex "core-file $core" -ex "bt full" -batch | grep -v "New Thread" | grep -v "New LWP" >> $LOG_DEST_DIR/core.$PROCESS.$STB_IP.backtrace.txt
			# Show a short backtrace on the main page
			$GDB -ex "set solib-search-path $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP" -ex "set solib-absolute-prefix $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP" -ex "file $MOUNT_POINT/unstripped_processes/$PROCESS" -ex "core-file $core" -ex "bt" -batch | grep -v "New Thread" | grep -v "New LWP" >> $LOG_DEST_DIR/announce-core.$PROCESS.$STB_IP.backtrace.txt
		else
			echo "No GDB found; unknown architecture:"
			file $core
		fi
		# Add the current unstripped process to an archive. The builds themselves might be deleted, so we preserve the binaries
		pushd $MOUNT_POINT/unstripped_processes
		tar rvf $LOG_DEST_DIR/processes.$STB_IP.tar $PROCESS
		popd
	done

	gzip $LOG_DEST_DIR/processes.$STB_IP.tar

	# We need to clean up in two places; the first was created on the STB, the second was already copied prior to calling post_run.sh
	echo "Now deleting the rootfs copied from $STB_IP in $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP"
	rm -rf $MOUNT_POINT/fs/NDS/results/.rootfs.$STB_IP
	echo "Now deleting the rootfs tar file"
	rm $MOUNT_POINT/fs/NDS/results/rootfs.$STB_IP*.tar $LOG_DEST_DIR/rootfs.$STB_IP*.tar
else
	echo "No core dumps found"
fi

# ---------------------------------
# Logs post proccessing 
# ---------------------------------

# tests  adding and skipping of post proccessors
get_value $INI_FILE MSL_TEST post_proc_add POST_PROC_ADD
echo "\$POST_PROC_ADD=$POST_PROC_ADD"
get_value $INI_FILE MSL_TEST post_proc_skip POST_PROC_SKIP
echo "\$POST_PROC_SKIP=$POST_PROC_SKIP"

# runing the post processor
SCRIPT="python $VIEW_SCRIPTS/post_processor/post_processor.py"
SCRIPT_DIR="$VIEW_SCRIPTS/post_scripts"
POST_PROC_REPORT=${LOG_DEST_DIR}/announce-_post_processors.txt
DMS_PLATFORM=`cat $MOUNT_POINT/dms_platfrom_name`
JSON_CONFIG_FILE="$SCRIPT_DIR/post_parsers.json"
EXECUTE="$SCRIPT --log-path $LOG_DEST_DIR --script-path $SCRIPT_DIR --platform $DMS_PLATFORM --config-file $JSON_CONFIG_FILE"
if [[ -n "$POST_PROC_ADD" ]]; then
	EXECUTE="$EXECUTE --add=\"$POST_PROC_ADD\""
fi

if [[ -n "$POST_PROC_SKIP" ]]; then
	EXECUTE="$EXECUTE --skip=\"$POST_PROC_SKIP\""
fi 

$EXECUTE >> $POST_PROC_REPORT

#=========================================== Manual "Artifact Pusher" ========================================================
# This will eventually be replaced by a proper artifact pusher via CI, but for now, we'll use this. 24/9/12

# Remote configuration
REMOTE_USER=msl_1
REMOTE_SERVER=agripas.il.nds.com
REMOTE_PATH="/extra/views/CI_Logs"

# We'll determine if we're running as a slave or master based on the mount directory. It's ugly, but it workrs
if [[ "$MOUNT_POINT" == *slave1* ]]
then
	SLAVE="_slave1"
else
	SLAVE=""
fi
# Extract the job id from the directory name.
JOB_ID=`pwd | sed "s#.*w_drive/\([0-9]*\)/.*#\\1#"`
REMOTE_PATH="$REMOTE_PATH/$JOB_ID"

# Convert the jobid to a baseline using the "job status" page. Yes, this is a hack (one of many in this section...)
BASELINE=`wget "http://ci/jobserver/user_tools/job_status/index.php?tag=&jobid=$JOB_ID" -O - 2>/dev/null | grep "baseline=" | sed "s/.*baseline=\([^@]*\)@.*/\\1/"`
get_value $INI_FILE MSL_TEST scenario-name SCENARIO_NAME

# Some projects have more than one MAC. We'll always take the first one
MAC=`cat $MOUNT_POINT/mac | head -n 1`

LOG="$LOG_DEST_DIR/log$SLAVE.txt"
MD5SUM=`md5sum $LOG | cut -d" " -f1`

# Convert the timestamps (unix epoch) in the log to the hippo format (YYYYY:mm:dd HH:MM:SS)
START_TIME=`date +"%Y:%m:%d %H:%M:%S" -d @\`grep "NDS:" $LOG | head -n 1 | sed "s/NDS:\s^\(.*\)\s.*!.*/\1/g"\``
END_TIME=`date +"%Y:%m:%d %H:%M:%S" -d @\`grep "NDS:" $LOG | tail -n 1 | sed "s/NDS:\s^\(.*\)\s.*!.*/\1/g"\``

# Check if the test passed or failed. To pass, summary.txt must contain at least one "pass" without any "fail"
SUMMARY_FILE="$LOG_DEST_DIR/summary.txt"
grep -q -s -l "^pass$" $SUMMARY_FILE
PASS=$?
grep -q -s -l "^fail$" $SUMMARY_FILE
FAIL=$?

if [[ "$PASS" -eq 0 && ! "$FAIL" -eq 0 ]]
then
	TEST_RESULT="pass"
else
	TEST_RESULT="fail"
fi

HIPPO_DAT_FILE="hippo$SLAVE.dat"

## This is not just a script variable, but also required by our version of dropbear (to find the known_hosts file) 
#export DROPBEARHOME=$MOUNT_POINT/$MOUNT_TO_BUILDROOT/automation/dropbear-rsync
#$DROPBEARHOME/dbclient -i $DROPBEARHOME/.ssh/id_rsa $REMOTE_USER@$REMOTE_SERVER "mkdir -p $REMOTE_PATH"
#$DROPBEARHOME/dbclient -i $DROPBEARHOME/.ssh/id_rsa $REMOTE_USER@$REMOTE_SERVER "touch $REMOTE_PATH/Test_$SCENARIO_NAME"
## We always copy log, serial_log, and serial_boot_log from the STB. We also always copy pre_run and post_run
#rsync -a -v -z -e "$DROPBEARHOME/dbclient -i $DROPBEARHOME/.ssh/id_rsa" $LOG_DEST_DIR/log$SLAVE.txt* $LOG_DEST_DIR/serial_log$SLAVE.txt $LOG_DEST_DIR/serial_boot_log$SLAVE.txt* $LOG_DEST_DIR/*_run$SLAVE.txt* $LOG_DEST_DIR/cdit_log.$STB_IP*.txt* $REMOTE_USER@$REMOTE_SERVER:$REMOTE_PATH
## Only copy the run_test.txt and XML files if this is from the GW. This will avoid a timing issue if two post_run.sh scripts run at the same time
#if [[ "x$SLAVE" = "x" ]]
#then
	#rsync -a -v -z -e "$DROPBEARHOME/dbclient -i $DROPBEARHOME/.ssh/id_rsa" $LOG_DEST_DIR/summary.txt $LOG_DEST_DIR/stb_python.txt $LOG_DEST_DIR/run_test.txt* $LOG_DEST_DIR/*xml* $REMOTE_USER@$REMOTE_SERVER:$REMOTE_PATH
	## Summarize the test results, to make it easy to find a log
	#$DROPBEARHOME/dbclient -i $DROPBEARHOME/.ssh/id_rsa $REMOTE_USER@$REMOTE_SERVER "echo \"$JOB_ID $SCENARIO_NAME $BASELINE $TEST_RESULT\" >> $REMOTE_PATH/../summary.txt"
#fi
## Create the hippo data file
#$DROPBEARHOME/dbclient -i $DROPBEARHOME/.ssh/id_rsa $REMOTE_USER@$REMOTE_SERVER \
#"echo \"version=$BASELINE
#platform=$DMS_PLATFORM
#mac=$MAC
#md5sum=$MD5SUM
#from_time=$START_TIME
#to_time=$END_TIME \" > $REMOTE_PATH/$HIPPO_DAT_FILE"

set +x
