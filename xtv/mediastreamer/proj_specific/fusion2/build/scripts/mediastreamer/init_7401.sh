#!/bin/bash

# this script should be piped to the session telnet 
echo "root"
sleep 1
echo "mkdir -p /build/$USER"
echo "mkdir /fifo"
echo "mkdir /NDS"
echo "mount 10.63.7.58:/ms/stb_storage/7401_fs/build/$USER /build/$USER"
sleep 1
echo "mount 10.63.7.58:/ms/stb_storage/7401_fs/build/$USER/NDS /NDS"
sleep 1
echo "mkdir -p /NDS/streams"
echo "mount 10.63.7.58:/ms/stb_storage/streams/cruise /NDS/streams"
sleep 1
echo "mkdir -p /NDS/recordings"
echo "cp /build/$USER/lib* /lib/."
echo "cd /build/$USER"
echo "insmod callisto_97401.ko"
sleep 5
echo "./jhmknods_nds.sh"
sleep 10


