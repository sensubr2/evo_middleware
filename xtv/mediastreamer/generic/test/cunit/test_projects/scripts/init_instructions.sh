#!/bin/bash

if [ "$1" = "print_only" ] ; then
    PRINT_ONLY=1
else
    PRINT_ONLY=0
fi

if [ -z $HOST_MNT ] ; then
    echo "HOST_MNT is not set"
    #got to sleep so echo is (because we're telneting this)
    sleep 2
    exit 1
fi

# this script should be piped to the session telnet 

if [ $PRINT_ONLY -eq 0 ] ; then
    if [ $STB_TYPE != "groveland" ] && [ $STB_TYPE != "dbs" ]; then
	sleep 1
	echo "root"
	sleep 1
    fi
fi

    echo "mkdir $NDS_OUTPUT_PATH 2>/dev/null"
    echo "mkdir $BUILD_OUTPUT_PATH 2>/dev/null"
    echo "mkdir $FIFO_OUTPUT_PATH 2>/dev/null"
echo "mkdir $TARGET_STB_RUN_OUTPUT_PATH 2>/dev/null"
echo "chmod 777 $TARGET_STB_RUN_OUTPUT_PATH"
    echo "mount -t nfs -o nolock,rw 10.63.7.58:/ms/stb_storage/7401_fs/build $BUILD_OUTPUT_PATH"
echo "mount -t nfs -o nolock,rw $HOST_STB_RUN_OUTPUT_MNT/$STB_IP $TARGET_STB_RUN_OUTPUT_PATH"

if [ "$MW_TYPE" = "fusion" ] ; then
    if [ $STB_TYPE = "groveland" ] ; then
	# wait for /host to be created and mounted
	echo "rm -f ~/host_mounted;"
	echo "while [ ! -s ~/host_mounted ] ; do sleep 1; mount | grep host > ~/host_mounted; done"
	echo "sleep 5"
    else
	echo "mkdir /host"
    fi
    echo "mount -t nfs -o nolock,rw $HOST_MNT /host"    
    echo "/host/boot/copy_stb.sh"
else #in mor
    echo "mount $HOST_MNT $NDS_OUTPUT_PATH  2>/dev/null" 
    echo "echo 4 > /proc/sys/kernel/printk"
fi

echo "echo 1 > /proc/sys/net/ipv4/tcp_fin_timeout"

if [ $PRINT_ONLY -eq 0 ] ; then
    FlushInstructions
fi

