#!/bin/bash

if [ -z "$SCRIPTS_DIR" ] ; then
    SCRIPTS_DIR="./"
fi

if [ -z "$STB_NAME" ] ; then
    source $SCRIPTS_DIR/select_stb.sh
fi

echo "Initializing $STB_IP..."
if [ $SILENT_MODE -eq 1 ] ; then 
    source $SCRIPTS_DIR/init_instructions.sh | telnet $STB_IP 2>/dev/null >/dev/null
else
    source $SCRIPTS_DIR/init_instructions.sh | telnet $STB_IP
fi
