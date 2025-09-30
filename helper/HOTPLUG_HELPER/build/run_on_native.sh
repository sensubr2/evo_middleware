#!/bin/bash

NEW_ROOT_DIR=/test_env/`whoami`/`./util_get_view_name.sh`/cunit

./util_testenv_prepare.sh $NEW_ROOT_DIR clean

#make all executable
chmod -R 777 $NEW_ROOT_DIR

echo
echo ========================================
echo =========== RUNNING THE TEST ===========
echo ========================================
echo 

#run chroot
#/usr/sbin/chroot $NEW_ROOT_DIR /bin/bash test.sh 2>&1 |tee ./build_out/run_on_native.log

$NEW_ROOT_DIR/NDS/bin/hotplug_helper_tst_process 2>&1 |tee ./build_out/run_on_native.log
echo -ne '\a';sleep 0.1;echo -ne '\a';sleep 0.1;echo -ne '\a'
