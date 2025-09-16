#!/bin/bash

# this script should be piped to the session telnet 

if [ ! -z "$STB_RPC_PORT" ] ; then
    sleep 2
    echo -n -e "root\r\n"
    sleep 2
    echo -n -e "root\r\n"
    sleep 2
    echo -n -e "root\r\n"
    sleep 2
    echo -n -e "off $STB_RPC_PORT\r\n" 
    sleep 1
    echo -n -e "Y\r\n"
    sleep 3
    echo -n -e "on $STB_RPC_PORT\r\n"
    sleep 1
    echo -n -e "Y\r\n"
    sleep 1 
    echo -n -e "Exit\r\n\r\n"
    sleep 2
else
    sleep 1 
    echo root
    sleep 1
    echo reboot
    sleep 1
fi
echo "done rebooting"


