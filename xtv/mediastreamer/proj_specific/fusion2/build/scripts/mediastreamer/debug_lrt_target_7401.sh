#!/bin/bash

if [ $# -ne 1 ] ; then
    echo "Usage: debug_lrt_target_7401.sh <port>"
    exit 1
fi

port=$1

# this script should be piped to the session telnet 
echo "root"
sleep 1
echo "killall -9 labrat_mediastreamer_process 2>&1 1>/dev/null"
echo "killall -9 gdbserver 2>&1 1>/dev/null"
sleep 1
echo "cd /NDS/bin"
echo "rm -f ./labrat_mediastreamer_process_7401.log"
echo "gdbserver x:$port ./labrat_mediastreamer_process > labrat_mediastreamer_process_7401.log"

sleep 86400 # sleep for a day - this should be enough...


