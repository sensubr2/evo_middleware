#!/bin/bash
# if we work with disk > 2TB, then use the groups with LBA emulation and run test configurations for 3TB
 
cap=`hdparm -I /dev/sda | grep LBA48 | cut -d ' ' -f7`
echo Disk capacity = $cap sectors
if [ $cap -le 4294967296 ]
then
	echo "disk  < 2 TB"
	# --------Disk_Based_500Gb for big disks using LBA emulation configuration
	./xtvfs_process ./groups/LongTests1_DiskBased.grp > LOG_LongTests1_DiskBased.txt
	mv xtvfs-Results.xml xtvfs-Results_LongTests1_DiskBased.xml

	# --------Disk_Based_4k_500Gb for big disks using LBA emulation configuration
	./xtvfs_process ./groups/LongTests2_DiskBased4K.grp > LOG_LongTests2_DiskBased4K.txt
	mv xtvfs-Results.xml xtvfs-Results_LongTests2_DiskBased4K.xml

	#---------Partition_based_1TB for big disks using LBA emulation configuration
	./xtvfs_process ./groups/LongTests3_PartitionBased.grp > LOG_LongTests3_PartitionBased.txt
	mv xtvfs-Results.xml xtvfs-Results_LongTests3_PartitionBased.xml

else
	echo "disk has size > 2 TB, in the meantime we do not run LongTests in 3TB configuration"
fi
