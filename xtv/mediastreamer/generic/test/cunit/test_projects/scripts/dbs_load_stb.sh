#!/bin/sh

echo "mount -t nfs -o nolock,rw $HOST_MNT /NDS"
echo "cd /NDS/drivers/modules/debug"
echo "dmesg -n 1"
echo "klogd -c 1"
echo "insmod callisto_adb_bios.ko"
echo "insmod callisto_97335.ko"
echo "insmod callisto_adb_periph.ko"
echo "insmod callisto_periph.ko"
echo "insmod callisto_tuner.ko"
echo "cd /NDS/drivers/scripts/debug"
echo "./jhmknods_adb.sh"
echo "./bumpup.sh"
echo "cd /NDS/bin"
echo "ulimit -c unlimited"
echo "killall -9 dhcpcd"
sleep 30