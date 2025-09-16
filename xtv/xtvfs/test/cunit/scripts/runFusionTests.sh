#!/bin/bash
## File: runFusionTests.sh
## Author: N Voss
## Module: XTVFS
## Description: script to run XTVFS tests in various scenarios
## Assumes the images of xtvfs.ko, xtvfs_format, xtvfs_process, and gdisk
##  are found in the directory /mnt/nfs.
## Assumes the disk is called /dev/sda.  This script will destroy all info on the disk  
## disk will be mounted to the directory /NDS
mkdir /NDS
read -p "About to reformat /dev/sda - all data will be lost! Continue (y/n)? " yn
case "$yn" in
	y) ;;
	Y) ;;
	*)  exit;;
esac
echo will now reformat Hard Disk /dev/sda and mount partition /dev/sda1 to /NDS
umount /NDS
## Check disk size and continue only if disk > 2 TB
./is2TB.sh /dev/sda
smallDisk=$?
if [ $smallDisk -ne 0 ]
then
	./xtvfs_format /dev/sda1 d
else
# disk bigger than 2 TB. Need to use sgdisk. Create partition of 1 TB for partition based test
	./createGPT.sh "/dev/sda" "1TB"
	./xtvfs_format /dev/sda1 p4k
fi
mount -t xtvfs /dev/sda1 /NDS
echo Run FastKernel group on small disk, partition with 4k sector size
./xtvfs_process groups/FastKernel.grp > fksm.log
if [ $smallDisk -ne 0 ]
then
	echo Disk is smaller than 2 TB. Not running 3 TB tests.
	exit
fi
#now create a big one partition on a > 2 TB disk
./createGPT.sh /dev/sda 
if [ $? -ne 0 ]
then
	echo Create partition with sgdisk failed
	exit 1
fi
./xtvfs_format /dev/sda1 p4k
if [ $? -ne 0 ]
then
	echo format failed. Check if it is compiled for 3 TB
	exit 1
fi
mount -t xtvfs -o cluster /dev/sda1 /NDS
echo Run FastKernel tests on 3T disk
./xtvfs_process groups/FastKernel.grp > fklg.log
echo Run FastKernel tests on 3T disk with fill of 2T
./xtvfs_process groups/FastKernel3T.grp > fk3Tfill.log
