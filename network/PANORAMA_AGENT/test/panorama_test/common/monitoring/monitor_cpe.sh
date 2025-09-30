#! /bin/bash

TCPDUMP=/usr/sbin/tcpdump
VERBOSE=1

SCRIPT_NAME=`basename $0`

debug_print()
{
	if [ $VERBOSE -eq 1 ]; then
		echo "$SCRIPT_NAME: $@"
	else
		logger "$SCRIPT_NAME: $@"
	fi
}

usage() 
{
	debug_print "Usage:"
	debug_print "monitor_cpe.sh <TOP_DIRECTORY> [ACS_IP]"
	debug_print "If ACS_IP is not defined it is set to 88.134.254.39"
}



if [ $# -lt 1 ]; then
	usage 
	exit 1
fi

TOP_DIR=$1
if [ ! -d $TOP_DIR ]; then
	echo "No such a directory $TOP_DIR"
	exit 1
fi

PROCESS=panorama_test_process
FULL_PATH_PROCESS=$TOP_DIR/$PROCESS
if [ ! -f $FULL_PATH_PROCESS ]; then
	echo "PANORAMA process not found ($FULL_PATH_PROCESS)"
	exit 1	
fi

PROCESS=../panorama_test_process

if [ -z $2 ]; then
	ACS_IP="88.134.254.39"
fi

debug_print "ACS IP is $ACS_IP"

cd $TOP_DIR

#we want to have core dump
ulimit -c unlimited

while [[ 1 == 1 ]]; do
	DATE=`date +"%H_%M_%S_%d_%m_%y"`
	debug_print "directory is $DATE"

	if [ ! -d $DATE ]; then
		debug_print "creating directory $DATE"
		mkdir $DATE
	fi

	debug_print "Entering $DATE..."
	cd $DATE

	debug_print "Starting tcmpdump..."
	$TCPDUMP -i eth0 host $ACS_IP -s 65535 -w netcap.pcap > tcpdump_msg.txt 2>&1 &
	if [ $? -ne 0 ]; then
		echo "failed to start $TCPDUMP, aborting"
		exit 1
	fi
	TCPDUMP_PID_NUMBER=`jobs -p %?'$TCPDUMP'`
	debug_print "tcpdump PID is $TCPDUMP_PID_NUMBER"
	
	debug_print "Starting $PROCESS..."
	$PROCESS >log_run.txt 2>&1 &
	PAN_PID_NUMBER=`jobs -p %?'$PROCESS'`
	debug_print "$PROCESS PID is $PAN_PID_NUMBER"
	if [ -z $PAN_PID_NUMBER ]  || [ -z $TCPDUMP_PID_NUMBER ]; then
		debug_print " Warning PID is NULL for $TCPDUMP or `basename $FULL_PATH_PROCESS` (PAN_PID_NUMBER=$PAN_PID_NUMBER, TCPDUMP_PID_NUMBER=$TCPDUMP_PID_NUMBER)"
	fi

	wait $PAN_PID_NUMBER

	debug_print "$PROCESS exited"
	#kill tcpdump
	debug_print "Killing $TCPDUMP..."
	kill -9 $TCPDUMP_PID_NUMBER
	#give time to the process killed so that the jobs' table get updated
	sleep 2
	#just to be sure the process is dead...
	kill -9 $PAN_PID_NUMBER 2>/dev/null

	debug_print "Exiting directory $DATE"
	debug_print "============================="
	cd - > /dev/null
done
