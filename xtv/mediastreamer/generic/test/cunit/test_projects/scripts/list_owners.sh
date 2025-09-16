#!/bin/bash

source ./common.sh #for ReadYOrN
source ./lock_funcs.sh #for locks info
source $STB_MAP_FILE

if [ "$1" = "-l" ] ; then
    LONG=yes
fi

i=1
while [ $i -le ${#STBs[*]} ] ; do
    SetLockFileName ${STBsIP[$i]}
    #lock_file_name=$LOCKS_FOLDER/${STBsIP[$i]}.lock
    if [ -f $lock_file_name ] && [ ! -z "`find $lock_file_name -mmin -$lock_time`" ]; then
	used=true
	GetCurrentOwnerOfLockFile $lock_file_name
	since=`stat -c %y $lock_file_name | cut -d ' ' -f 2 | cut -d '.' -f 1`
    else
	used=false
    fi
    #ping -w 1 ${STBsIP[$i]} > /dev/null
    #ping_result=$?
    echo -n -e "$i:\t${STBsIP[$i]}\ttype:${STBsType[$i]}\t"
    if [ $used = "true" ] ; then 
	echo -n -e "is locked by $owner\tsince $since "
	if [ "$LONG" = "yes" ] && [ -f $lock_file_name ] ; then 
	    echo -n "[`cat $lock_file_name`]"
	fi
    else
	echo -n "is free " 
    fi

#    if [ $ping_result -eq 0 ] ; then
#	echo -n "and is responding"
#    else
#	echo -n "and is not responding"
#    fi
    echo ""
    ((i++))
done
