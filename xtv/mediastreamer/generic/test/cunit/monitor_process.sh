#!/bin/sh

process_name=$1
is_alive_file_name=$2
initial_wait=$3

if [ $# -ne 3 ] ; then
    echo "Usage $0 <process_name> <is_alive_file_name> <initial_wait>"
    exit 1;
fi

touch $is_alive_file_name

# initial sleep for process to boot
sleep $initial_wait

#wait until the process dies
ps -ef \ ps \ pgrep - depends on the platform
proc=`ps -ef 2>&1 | grep "invalid option"`
if [ -z "$proc" ] ; then
    ps=`ps -ef | grep $process_name | grep -v monitor_process | grep -v grep`
    while [ ! -z "$ps" ] ; do
	sleep 1;
	ps=`ps -ef | grep $process_name | grep -v monitor_process | grep -v grep`
    done
else
    proc=`pgrep $process_name 2>&1 | grep "command not found"`
    if [ -z "$proc" ] ; then
	ps=`pgrep $process_name | grep -v monitor_process | grep -v grep`
	while [ ! -z "$ps" ] ; do
	    sleep 1;
	    ps=`pgrep $process_name | grep -v monitor_process | grep -v grep`
	done
    else
	ps=`ps | grep $process_name | grep -v monitor_process | grep -v grep`
	while [ ! -z "$ps" ] ; do
	    sleep 1;
	    ps=`ps | grep $process_name | grep -v monitor_process | grep -v grep`
	done
    fi
fi

# ps=`ps | grep $process_name | grep -v monitor_process | grep -v grep`
# while [ ! -z "$ps" ] ; do
#     sleep 1;
#     ps=`ps | grep $process_name | grep -v monitor_process | grep -v grep`
# done

echo "$process_name not running any more, exiting and removing is_alive file from $is_alive_file_name"
rm $is_alive_file_name
