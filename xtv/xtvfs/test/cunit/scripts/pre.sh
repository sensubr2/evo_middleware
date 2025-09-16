#check if received input arguments
if [ $# -eq 0 ]
then
	#error exit
	echo "No arguments supplied. For example: /dev/sda"
	exit
fi 
#clear disk
sgdisk -Z $1
#get end sector
ENDSECTOR=`sgdisk -E $1 | tail -1`
echo ENDSECTOR=$ENDSECTOR
#create new partition on all the disk
sgdisk -n 1:2048:$ENDSECTOR -c 1:"XTVFS" -t 1:0700 $1
ret=$?
#list partition table
sgdisk -p $1
#check return status
if [ $ret -ne 0 ]
then
	#error exit
	echo "creation of new partition failed"
	exit 1
fi 

