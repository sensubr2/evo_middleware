#!/bin/bash

test_project_name=`pwd | sed 's|.*/\(.*\)|\1|g'`
echo "run script is disabled for now, please run msl ineractive ..."
echo "mkdir /host"
echo "mount -t nfs -o nolock,rw 10.63.7.58:/ms/stb_storage/7401_fs/build/$USER/cunit/$test_project_name/BigEndian /host"
echo "/usr/sbin/iptables -F"

echo "To run application use /host/unified_startup.sh . /host FORMAT"
echo "and don't forget to run between runs: umount /mnt/nds/nvram /mnt/nds/disk"

