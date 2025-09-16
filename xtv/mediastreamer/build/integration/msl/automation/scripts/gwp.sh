set -x
date
#========================================  test setup configuration ========================================================
#supported configuration is:
#0)FORMAT			[yes, no]
#1)FRAGMENTATION 	[yes, no]
#2)NCQ 				[enable, disable]	enable(ncq=31), disable(ncq=1)
#3)XTVFS FLUSHRATE	[0, 5]
#4)FOUR_K			[yes, no]

FORMAT="yes"
FRAGMENTATION="yes"
NCQ="enable"
FLUSHRATE="0"
FOUR_K="yes"
#need to add validation of the parameters

#in case running one or more lrs tests need to be performed before the iterations section
#(in case of several lrs calls, put their relative path in a file)
#if not necsessery: PREPARATION_LRS=0
PREPARATION_LRS="/UPC_GW_Performance/5SR.lrs"

#this test is going to run $ITERATIONS times
GWP_TEST="/UPC_GW_Performance/GWP_test.lrs"
#number of iterations to repeat on per test
ITERATIONS=1

#CI mounts by itself. if CI then MOUNT should be "false"
MOUNT="false"

#===========================================  CI interface  ===========================================================================
STB_IP=$1
LOG_DEST_DIR=$2
MOUNT_POINT=$3
VIEW_ROOT=/view/mibenami_MSL_Int_child_agripas/vobs/
BUILD_ROOT=`pwd |xargs dirname |xargs dirname`

test -d $LOG_DEST_DIR || mkdir $LOG_DEST_DIR
#CI kills current proccess if it hasn't completed during the schduled timeout
echo $$ > $LOG_DEST_DIR/pid.txt

#========================================  starting test =============================================================
source ./Main_sequence.sh && echo "-- Test completed successfully --" || echo "-- Test failed!! --"
