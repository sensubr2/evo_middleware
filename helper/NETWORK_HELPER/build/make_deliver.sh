#!/bin/bash

case `uname` in
    Linux)
        BASIC_PATH=/bin
        NDS_HOST=linux;;
    *)
        BASIC_PATH=/usr/bin
        NDS_HOST=win32;;
esac
UB_PATH=/usr/bin

usage() {
    ${BASIC_PATH}/echo "ERROR: "$1
    ${BASIC_PATH}/echo "Usage: `basename $0` NDS_PLATFORM NDS_BUILD_TYPE OUTPUT_DIR NDS_LIB_BIN"
    exit $2
}

if [ $# -ne 4 ]; then
    usage "Invalid parameter number" 1
fi

NDS_PLATFORM=$1
NDS_BUILD_TYPE=$2
SOURCE_DIR=$3/${NDS_BUILD_TYPE}/${NDS_PLATFORM}
NDS_LIB_BIN=$4

if [ -z "`${UB_PATH}/find ${SOURCE_DIR} -name ${NDS_LIB_BIN}`" ]; then
    usage "Can't find the library named ${NDS_LIB_BIN} in ${SOURCE_DIR}" 2
fi

if [ -z "`cleartool lsact -cact`" ]; then
    usage "You must set an activity before delivering a library" 3
fi

Update_or_create_file() {
    SOURCE_DIR=${1}
    ELEM=${2}
    RESULT_STRING="`cleartool lsco -cview ${ELEM}`"
    RESULT_NUM=$?
        
    if [ -z "${RESULT_STRING}" ]; then
        if [ ${RESULT_NUM} -eq 0 ]; then
            cleartool co -nc ${ELEM}
            ${BASIC_PATH}/echo "Check out ${ELEM}"
            ${UB_PATH}/find ${SOURCE_DIR} -name ${ELEM} -exec ${BASIC_PATH}/cp -f {} . \;
            cleartool ci -nc ${ELEM}
        else
            [ -z "` cleartool lsco -cview .`" ] && cleartool co -nc . && CI=YES || CI=NO
            ${UB_PATH}/find ${SOURCE_DIR} -name ${ELEM} -exec ${BASIC_PATH}/cp -f {} . \;
            cleartool mkelem -ci -nc ${ELEM}
            [ ${CI} = YES ] && cleartool ci -nc . && ${BASIC_PATH}/echo "Check in `${BASIC_PATH}/basename \`${BASIC_PATH}/pwd\``"
        fi
    fi
}

CD_and_MKDIR_dir_if_required() {
    DIR=${1}
    RESULT_STRING="`cleartool lsco -cview ${DIR}`"
    RESULT_NUM=$?
        
    if [ -z "${RESULT_STRING}" ]; then
        if [ ${RESULT_NUM} -ne 0 ]; then
            [ -z "`cleartool lsco -cview .`" ] && cleartool co -nc .
            cleartool mkdir -nc ${DIR}
            ${BASIC_PATH}/echo "Create and add to clearcase ${DIR}"
        fi
    fi
    cd ${DIR}
    [ $? -eq 0 ] && ${BASIC_PATH}/echo "Enter in ${DIR} directory" || ${BASIC_PATH}/echo "Can NOT enter in ${DIR} directory"
}

(cd ../lib &&
 CD_and_MKDIR_dir_if_required ${NDS_PLATFORM} &&
 CD_and_MKDIR_dir_if_required ${NDS_HOST} &&
 CD_and_MKDIR_dir_if_required ${NDS_BUILD_TYPE} &&
 Update_or_create_file ${SOURCE_DIR} ${NDS_LIB_BIN} &&
 if [ ! -z "`cleartool lsco -cview .`" ]; then cleartool ci -nc . ; fi)
