#!/bin/sh

if [ ! -f multi_platform_proj_params ] ; then 
    echo "This is script can only be ran from a multi platform test project"
    echo "You should have a file name multi_platform_proj_params with specific structure for this."
    echo "Refer to http://doogle:90/Download.aspx?ObjectID=!V3!ILDMPRODUCTION1!C!D$208383!D for more info"
fi

source multi_platform_proj_params

MULTI_PLATFORM_TEST_PROJECT_DIR=`pwd`

echo "Cleaning slave test project: $SLAVE_TEST_PROJECT"
cd ../$SLAVE_TEST_PROJECT
./clean.sh 

echo "Cleaning master test project: $MASTER_TEST_PROJECT"
cd ../$MASTER_TEST_PROJECT
./clean.sh 


