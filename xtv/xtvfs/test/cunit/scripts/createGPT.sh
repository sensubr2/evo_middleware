#!/bin/bash
# This script check if disk size is bigger than 2 TB.
# Parameters: 
#	param 1: disk name e.g. /dev/sda
#	param 2: if exist and take the value of 1TB, force the partition size to be 1 TB
# return: 0 if OK, 1 otherwise


if [ $# -eq 0 ]
then
	#error no input arguments, assume < 2 TB
	echo "Device name needed. For example: /dev/sda"
	exit 1
fi 
TB1=$2
#clear disk
sgdisk -Z $1 > /dev/null 2>&1
#get end sector
ENDSECTOR=`sgdisk -E $1 | tail -1` > /dev/null
ret=$?
#check return status
if [ $ret -ne 0 ]
then
	#error exit
	echo "sgdisk failed"
	exit $ret
fi 
if [ a$TB1 = "a1TB" ]
then
	# force size of 1 TB or smaller
	if [ $ENDSECTOR -gt 1953125000 ]   #1 TB
	then
		ENDSECTOR=1953125000
	fi
fi
echo ENDSECTOR=$ENDSECTOR
#create new partition on all the disk
sgdisk -n 1:2048:$ENDSECTOR -c 1:"XTVFS" -t 1:0700 $1 > /dev/null
ret=$?
#list partition table
sgdisk -p $1 | grep -i xtvfs
#check return status
if [ $ret -ne 0 ]
then
	#error exit
	echo "creation of new partition failed"
	exit $ret
fi 

