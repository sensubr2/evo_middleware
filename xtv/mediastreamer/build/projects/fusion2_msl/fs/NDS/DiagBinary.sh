#!/bin/sh

####################
### DIAG_Binary  ###
####################
	
# Check if is Flash Version

host=10.63.3.144
if [[ -f /NDS/config/docsis_build ]]
	then
	no_network=true
	echo "------------------- Check if Docsis already Load ---------------------"
	test_conn.sh "$host" 21 && no_network=false
	if $no_network; then
		##request IP from Docsis####
		echo "enabling udhcp"                                                                                                                                   
		udhcpc -i br0 -V STB-UPC-Int -C -s /etc/udhcpc.script || exit $?   
	fi
	# retry test_conn.sh till success or failure
	$no_network && sleep 10
	$no_network && test_conn.sh "$host" 21 && no_network=false
	
	# retry $RETRY_TIMES till failure
	RETRY_TIMES=2
	n=1
	while $no_network && [ $n -le $RETRY_TIMES ]; do
		test_conn.sh "$host" 21 && no_network=false
		$no_network && { echo "*** Retry in 10 seconds"; sleep 10; } 
		let n++
	done
	if $no_network; then
		echo "FATAL NETWORK UNAVAILABLE"
		exit 1
	fi
fi

#$1= mounting point for saving the binary logs
#$2= server to get time 
mount_point_for_saving_binary_logs()
{
	echo "mkdir /binary_logs"
	mkdir -p /binary_logs
	echo "mount $1 /binary_logs"  
	mount -t nfs -o tcp,nolock $1 /binary_logs/
	rdate -s  $2 # set time in the STB from benson server 
	# UTC_Hour=`date +%H`
	# Local_Hour=`expr $UTC_Hour + $3`
	FileName="`date +%d-%b-time`-`date +%H-%M-%S`"
	echo "FileName=$FileName"
	MONTH_FOLDER="`date +%Y-%b`"
	mkdir -p /binary_logs/$MONTH_FOLDER/$MAC/$FileName
	chmod -R 777 /binary_logs/$MONTH_FOLDER/$MAC/$FileName/
	umount /binary_logs
	echo "mount -t nfs -o tcp,nolock,sync $1$/MONTH_FOLDER/$MAC/$FileName /binary_logs"
	mount -t nfs -o tcp,nolock,sync $1/$MONTH_FOLDER/$MAC/$FileName /binary_logs
	chmod -R 777 /binary_logs
	dmesg -c
   #  echo 1 > /proc/sys/vm/block_dump
	# while true; do sleep 1; dmesg -c; done > /binary_logs/Serial_log.txt &
	# echo $IP > /binary_logs/IP.txt # save the IP number in text file 
	# chmod 777 /NDS/bin/copy_DB
	# /NDS/bin/copy_DB &
}
echo "LINE 218"
#mount Linux server in order to save DIAG binary logs 
{
    IP=$(ifconfig | grep -m 1 "inet addr:1" | awk -F: '{print $2}' | awk -F " " '{print $1}' )
	echo "IP=$IP"
	split_IP=$(echo $IP |awk -F"." '{print $1,$2,$3,$4}')
	echo "split_ip=$split_IP"
	#  grep -m 1 "inet addr:1" = get only the first raw that start with "inet addr:1"
	# awk -F " " '{print $1}' = separate the string by "  "  and get the first variable
	#awk -F: '{print $2}' =  separate the string by ":"  and get the second variable
	# awk -F"." '{print $1,$2,$3,$4}' = separate the string by "." and save the 4 first variable
	echo $split_IP
	set -- $split_IP
	# getting the MAC address
	MAC=$(ifconfig eth0| grep "HWaddr" | awk -F " " '{print $5}' | awk -F ":" '{print $1 "_" $2 "_" $3 "_" $4 "_" $5 "_" $6}')
	echo "MAC:$MAC"
	
	# check where the stb is runing by IP IN – 10.201.*.*;  IL- 10.32-63.*.*;   FR – 172.21.*.*
	
			  echo "Israel"
			  # <path for saving the logs><server in order to get the date>
			  mount_point_for_saving_binary_logs "10.63.3.144:/extra/projects/cogeco/" "10.63.3.144" 
}
done

