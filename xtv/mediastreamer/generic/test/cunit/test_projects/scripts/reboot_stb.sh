#!/bin/bash

error_nfy_mail="/users/ms/cunit_testing/error_notification.email"

REBOOT_TIME=39

if [ -z "$SCRIPTS_DIR" ] ; then
    SCRIPTS_DIR="./"
fi

if [ -z "$SILENT_MODE" ] ; then
    SILENT_MODE=0
fi

if [ -z "$STB_NAME" ] ; then
    source $SCRIPTS_DIR/select_stb.sh
fi
source $SCRIPTS_DIR/common.sh

if [ ! -z "$STB_RPC" ] ; then
    semaphore=$LOCKS_FOLDER/$STB_RPC.lock
    lockfile -l 30 $semaphore

    echo "Rebooting $STB_IP using remote power control (cold reboot)..."	 
    if [ $SILENT_MODE -eq 1 ] ; then 
	source $SCRIPTS_DIR/reboot_instructions.sh | telnet $STB_RPC 2>/dev/null >/dev/null
    else
	source $SCRIPTS_DIR/reboot_instructions.sh | telnet $STB_RPC
    fi

    sleep 2
    /bin/rm -f $semaphore
else
    echo "Rebooting $STB_IP by telneting to the box and calling reboot (software reboot)..."
    if [ $SILENT_MODE -eq 1 ] ; then 
	source $SCRIPTS_DIR/reboot_instructions.sh | telnet $STB_IP 2>/dev/null >/dev/null
    else
	source $SCRIPTS_DIR/reboot_instructions.sh | telnet $STB_IP 
    fi
fi


echo "`date +%H:%M:%S` Please wait while rebooting $STB_IP ..."
if [ $STB_TYPE = "groveland" ] ; then
    # On groveland we have seen that if you try to connect to early, sometimes the telnet stops responding
    sleep 60
    echo "Done sleeping 60 seconds - try to connect via telnet"
fi

# ping with max timeout of 2 minutes.
ping -w 120 -c 1 $STB_IP 2>/dev/null >/dev/null
# if it didn't respond after such a long period of wait.
if [ $? -ne 0 ] ; then
    mutt -s "STB $STB_IP doesn't ping after reboot - consider removing from stb_map!" `cat $error_nfy_mail`  < /dev/null
    exit 1
fi
echo "Ping to $STB_IP was successful"

connected=""
while [ -z "$connected" ] ; do 
    connected=`echo exit | telnet $STB_IP 2> /dev/null | grep Connected`    
    sleep 3
done
echo "`date +%H:%M:%S` telnet deamon is up"
sleep 10 # another safety margin
echo "`date +%H:%M:%S` Reboot done"

if [ "$STB_TYPE" == "dbs" ] ; then
    echo "Loading DBS kernel... "
    sleep 10
    source $SCRIPTS_DIR/dbs_load_stb.sh | telnet $STB_IP 2>/dev/null >/dev/null
    echo "Finish loading kernel..."
    sleep 10
fi

source $SCRIPTS_DIR/init_stb.sh
