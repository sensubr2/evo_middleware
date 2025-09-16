#!/bin/bash

source common.sh

# first parameter should be number of runs.
NUM_RUNS=$1

PROJECT_TAR_LIST="GPVR_release IPVoD_debug MOR_debug MOR_release UPC_multiroom UPC_server_debug"

ExecuteAutoRun()
{
    local id=$1
    # remove old folders
    cd $USER_LINUX_RESULTS_DIR
    PrintWithTime "rm -rf $PROJECT_TAR_LIST"
    rm -rf $PROJECT_TAR_LIST
    cd - > /dev/null # avoid the print
    rm -f $USER_LINUX_RESULTS_DIR/auto_run_$id.log
    rm -f $USER_LINUX_RESULTS_DIR/auto_run_$id.tar

    # run the auto run
    PrintWithTime "id=$id , running ./auto_run.sh short silent >> $USER_LINUX_RESULTS_DIR/auto_run_$id.log"
    ./auto_run.sh short silent >> $USER_LINUX_RESULTS_DIR/auto_run_$id.log 2>&1
    #echo "testing ..." >> $USER_LINUX_RESULTS_DIR/auto_run_$id.log

    # save into tar file the output
    PrintWithTime "run finished, copy the file"
    cd $USER_LINUX_RESULTS_DIR
    PrintWithTime "tar cvf auto_run_$id.tar auto_run_$id.log $PROJECT_TAR_LIST"
    tar cvf auto_run_$id.tar auto_run_$id.log $PROJECT_TAR_LIST > /dev/null 2>&1 # avoid the print
    cd - > /dev/null # avoid the print
}

PrintWithTime "testing auto run, running it for $NUM_RUNS times"
loop_index=1;
while [ $loop_index -le $NUM_RUNS ] ; do
    PrintWithTime "running auto_run for $loop_index time"
    ExecuteAutoRun $loop_index
    ((loop_index++))
done

PrintWithTime "Finish test!"