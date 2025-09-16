#!/bin/bash 
# if we work with disk > 2TB, then run use groups with LBA emulation small disks configurations
# and run test configurations of 3TB

function runGroup
{
	echo Running $1 group
	date
	./xtvfs_process ./groups/$1.grp > $1.log
	mv xtvfs-Results.xml $1-xtvfs-Results.xml
	[ -e core ] && chmod 777 core && mv core $1.core
	mv xtvfs.tmg $1-xtvfs.tmg
}

ulimit -c unlimited 
./is2TB.sh /dev/sda
retval=$?
if [ $retval != 0 ]
then
	echo "disk  < 2 TB"
	runGroup FastMor1_DiskBased

	# --------Disk_Based_4k
	runGroup FastMor2_DiskBased4K

	#---------Partition_based
	runGroup FastMor3_PartitionBased 

else
	echo "disk  > 2 TB"
	# --------Disk_Based_500Gb for big disks using LBA emulation configuration
	runGroup FastMor1_DiskBased_500Gb

	# --------Disk_Based_4k_500Gb for big disks using LBA emulation configuration
	runGroup FastMor2_DiskBased4K_500Gb

	#---------Partition_based_1TB for big disks using LBA emulation configuration
	runGroup FastMor3_PartitionBased_1TB

	#Create GPT partition table 
	./createGPT.sh /dev/sda
	retval=$?
	if [ $retval != 0 ]
	then
		 echo "GPT was not created. 3TB tests can not run"
		 exit $retval
	else
		 echo "GPT was created. Continue with 3TB tests"
	fi

	#---------- Cluster_based_3TB configuration
	runGroup FastMor4_PartitionBased3TB

	#---------- Cluster_based_3TB_fill configuration 
	runGroup FastMor5_PartitionBased3TB_fill
fi
