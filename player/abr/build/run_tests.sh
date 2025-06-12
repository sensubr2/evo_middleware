#!/bin/bash

set -u # Exit on use of uninitialised variables

#
# Configuration Variables
#
HOST_DIR="$2"
UNIT_TESTS_PATH=$HOST_DIR/UnitTests
MOCK_TESTS_PATH=$HOST_DIR/MockTests
COMPONENT_TESTS_PATH=$HOST_DIR/ComponentTests
OUTPUT_PATH=$HOST_DIR/output
SUMMARY_LOG=$OUTPUT_PATH/summary.log
TEST_LOG=$OUTPUT_PATH/testlog.txt
CTEST_LOG=$OUTPUT_PATH/ctestlog.txt
UNALIGNED_ACCESS_CMD="sed -n '/unaligned/ s/[^0-9]//gp' /proc/cpuinfo"

#
# Internal Variables
#

# Set to 1 if any test fails
FAILED=0
# Set to 0 if CPU doesn't report unaligned accesses
ENABLE_UNALIGNED_CHECK=1
# Set to 0 if unaligned accesses should be ignored
UNALIGNED_FAILS_TEST=1

#
# Functions
#

function log_message {
    echo $1 | tee -a $SUMMARY_LOG
}

function run_test {
    TEST_NAME=$1
    LOG_NAME=$2
    # record unaligned access count at start of test (if enabled)
    if [ $ENABLE_UNALIGNED_CHECK -ne 0 ]; then
        UNALIGNED_ACCESS_START=$( eval $UNALIGNED_ACCESS_CMD )
    fi
    # run test and save output
    ./$TEST_NAME --gtest_output=xml:${OUTPUT_PATH}/${TEST_NAME}-Results.xml >> $LOG_NAME 2>&1
    # record exit code
    RC=$?
    # check if unaligned access count has increased (if enabled)
    if [ $ENABLE_UNALIGNED_CHECK -ne 0 ]; then
        UNALIGNED_ACCESS_END=$( eval $UNALIGNED_ACCESS_CMD )
        UNALIGNED_ACCESSES=$(($UNALIGNED_ACCESS_END - $UNALIGNED_ACCESS_START))
    else
        UNALIGNED_ACCESSES=0
    fi
    # count failures in output
    TEST_FAILURES=$(grep -e "testsuites.*failures=" ${OUTPUT_PATH}/${TEST_NAME}-Results.xml | awk -F"\"" '{print $4}')
    # check if the test failed
    if [ $RC -eq 0 ] && [ $TEST_FAILURES -eq 0 ]; then
        log_message "$TEST_NAME passed :-)"
    elif [ $RC -ne 0 ]; then
        log_message "$TEST_NAME failed, $TEST_FAILURES failures reported"
        FAILED=1
    else
        log_message "$TEST_NAME succeeded but $TEST_FAILURES failures reported"
        FAILED=1
    fi
    if [ $UNALIGNED_ACCESSES -ne 0 ]; then
        if [ $UNALIGNED_FAILS_TEST -ne 0 ]; then
            log_message "$TEST_NAME had $UNALIGNED_ACCESSES unaligned accesses!"
            FAILED=1
        else
            log_message "$TEST_NAME had $UNALIGNED_ACCESSES unaligned accesses - ignored"
        fi
    fi
}

#
# Script itself starts here
#

echo "Creating $OUTPUT_PATH"
mkdir -p $OUTPUT_PATH

# Clear log files
echo -n "" > $TEST_LOG
echo -n "" > $CTEST_LOG

log_message "ABR CI Test Runner"

# Check support for unaligned access reporting from CPU

UNALIGNED_ACCESSES=$( eval $UNALIGNED_ACCESS_CMD )
if [ -z $UNALIGNED_ACCESSES ]; then
    log_message "Unaligned counter not present in /proc/cpuinfo. Disabling checks."
    ENABLE_UNALIGNED_CHECK=0
elif [ $UNALIGNED_ACCESSES -ne 0 ]; then
    log_message "$UNALIGNED_ACCESSES unaligned accesses before starting test run! Ignoring unaligned results"
    UNALIGNED_FAILS_TEST=0
fi

log_message "Running UnitTests"
cd $UNIT_TESTS_PATH
run_test UnitTests $TEST_LOG
run_test SystemCounterTests $TEST_LOG

#########################################################################################
############ MOCK TETS
########################################################################################

log_message "Running MockTests"
cd $MOCK_TESTS_PATH
run_test MockTests $TEST_LOG

#########################################################################################
############ COMPONENT TETS
########################################################################################

log_message "Running ComponentTests"
cd $COMPONENT_TESTS_PATH
run_test ComponentTests $CTEST_LOG

cd -

if [ $FAILED -ne 0 ]; then
    log_message "Some tests FAILED :-@"
    return 1
else
    log_message "All tests PASSED :-)"
    return 0
fi

