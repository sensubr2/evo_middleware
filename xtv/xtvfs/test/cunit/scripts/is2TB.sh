# This script check if disk size is bigger than 2 TB.
# Parameter: disk name e.g. /dev/sda
# return: 0 if disk is 3 TB, 1 otherwise

if [ $# -eq 0 ]
then
	#error no input arguments, assume < 2 TB
	echo "Device name needed. For example: /dev/sda"
	exit 1
fi 
DISKSIZE=`hdparm -I /dev/sda | grep LBA48 | cut -d ':' -f2`
if [ $? -ne 0 ]
then
	# error in running hdparm, assume < 2 TB
	exit 1
fi
echo Disk capacity = $DISKSIZE sectors
if [ $DISKSIZE -ge 4294967296 ]   #2 TB
then
	ret=0
else
	ret=1
fi
exit $ret
