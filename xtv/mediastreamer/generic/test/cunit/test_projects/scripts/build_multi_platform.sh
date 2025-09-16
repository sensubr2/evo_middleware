#!/bin/sh

if [ ! -f multi_platform_proj_params ] ; then 
    echo "This is script can only be ran from a multi platform test project"
    echo "You should have a file name multi_platform_proj_params with specific structure for this."
    echo "Refer to http://doogle:90/Download.aspx?ObjectID=!V3!ILDMPRODUCTION1!C!D$208383!D for more info"
fi

VOBS_DIR=`pwd | sed 's|\(.*/vobs\).*|\1|g'`
SCRIPTS_DIR=$VOBS_DIR/CMS_MEDIA_SERVICES/Media_Streamer/generic/test/cunit/test_projects/scripts

source multi_platform_proj_params
source $SCRIPTS_DIR/common.sh # load generic functions and read paramters (IP, RPC)

MULTI_PLATFORM_TEST_PROJECT_DIR=`pwd`

Cleanup()
{
    echo "Aborting..."
    
    for build_pid in `jobs -pr` ; do 
	echo "killing tree $build_pid"
	killtree $build_pid 2>/dev/null >/dev/null
    done
    
    while [ ! -z "`jobs -pr`" ] ; do
	echo "waiting for builds to exit..."
	sleep 1
    done
    
    FinishBuilds
}

FinishBuilds()
{
    result=0
    
    echo ""

    # like join in C will wait for the job to finish. Will also set $? to be the exit of the background job.
    wait $slave_build_job
    if [ $? -eq 0 ] ; then
        echo "Slave build was successful"
    else
        echo "Slave build failed"
	((result++))
    fi

    wait $master_build_job
    if [ $? -eq 0 ] ; then
        echo "Master build was successful"
    else
        echo "Master build failed"
	((result++))
    fi
    
    exit $result
}

trap 'Cleanup' SIGINT SIGKILL

echo "Compiling slave test project: $SLAVE_TEST_PROJECT to ${USER_LINUX_RESULTS_DIR}/${SLAVE_TEST_PROJECT}/build_log.txt"
cd ../$SLAVE_TEST_PROJECT
./build.sh $@ > ${USER_LINUX_RESULTS_DIR}/${SLAVE_TEST_PROJECT}/build_log.txt 2>&1 &
#./build.sh 2>1 > $MULTI_PLATFORM_TEST_PROJECT_DIR/slave_build.txt &
slave_build_job=$! #$! is the pid of the background job we just started.

sleep 2
echo "Compiling master test project: $MASTER_TEST_PROJECT to ${USER_LINUX_RESULTS_DIR}/${MASTER_TEST_PROJECT}/build_log.txt"
cd ../$MASTER_TEST_PROJECT
./build.sh $@ > ${USER_LINUX_RESULTS_DIR}/${MASTER_TEST_PROJECT}/build_log.txt 2>&1 &
#./build.sh 2>1 > $MULTI_PLATFORM_TEST_PROJECT_DIR/master_build.txt &
master_build_job=$! #$! is the pid of the background job we just started.

# wait until jobs are done...
while [ ! -z "`jobs -pr`" ] ; do
    echo -n "."
    sleep 1
done

# take the results and exit
FinishBuilds