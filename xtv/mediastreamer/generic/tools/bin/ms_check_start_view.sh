#!/bin/bash

# This script receives a view name as argument and checks if a view is started. 
# If it is not (i.e. does not appear in /view/), the script attempts to start it.
# Exit value of the script indicates whether the view was successfully started.
# 0 stands for success and 1 for failure.

if [ $# != 1 ] ; then
    echo "Usage: $0 view_name"
    exit 1
fi

if [ ! -d /view/$1 ] ; then 
    echo "$0: Environment view not available. Trying to start view $1"
    cleartool startview $1
    if [ $? -ne 0 ] ; then 
        # view not found
	echo "Cannot start view $1"
	exit 1
    else
	echo "View $1 started successfully"
	exit 1
    fi
fi
