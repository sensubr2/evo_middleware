#!/bin/sh

SOURCE_PATH=$1
SOURCE_FILE=$(basename $SOURCE_PATH)
OUTPUT_FILE=$2
BUILD_TYPE=$3
TEST_TYPE=$4

ADJUST_TESTCASE_CLASSNAME="s/classname=\"/classname=\"${TEST_TYPE}.${BUILD_TYPE}./"
ADJUST_TESTSUITE_NAME="s/<testsuite name=\"/<testsuite name=\"${TEST_TYPE}.${BUILD_TYPE}./"

# GoogleTest xml reports list disabled tests as notrun
# According to http://stackoverflow.com/a/14074664
# Jenkins expects disabled tests to be marked as skipped
# This awk script crudely mangles the xml to match the Jenkins output

awk '{ if ($1 == "<testcase" && match($0, "notrun")) print substr($0,0,length($0)-2) "><skipped/></testcase>"; else print $0;}' "${SOURCE_PATH}" | sed -- "${ADJUST_TESTCASE_CLASSNAME}" | sed -- "${ADJUST_TESTSUITE_NAME}" > "${OUTPUT_FILE}"
