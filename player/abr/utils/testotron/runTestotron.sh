#!/bin/bash
set -u

PYTHON_COMMANDS="${HOME}/testotron"
GENERIC_TEST_NAME="ABR_generic_auto_test_cmd"
TARGET=fupd-pac0302
STBTYPE=FUSION_PACE865_BCM7335_LNUX_01

# check if generic cmd exists
python ${PYTHON_COMMANDS}/findCommand.py -n "${GENERIC_TEST_NAME}"
if [ $? -ne 0 ]; then
# if not, add generic command
    echo "creating generic command ${GENERIC_TEST_NAME}"
    GENERIC_TEST_CMD="mkdir /host
mount -o nolock \${build_server_ip}:\${build_server_path} /host
ulimit -c unlimited
. /host/component_startup.sh /host /host
"
    echo -n "${GENERIC_TEST_CMD}" | python ${PYTHON_COMMANDS}/addCommand.py -n "${GENERIC_TEST_NAME}" -t 90 || exit 1
else
    echo "Found generic command ${GENERIC_TEST_NAME}"
fi

if [ -e makecomponent.sh ]; then
    HOST_IP=`/sbin/ifconfig eth0 | awk '/addr:(\w)/ {print $2}' | awk -F":" '{print $2}'`
    echo "Building ABR component and testing on Test-o-Tron"
    ./makecomponent.sh --target ${TARGET}
    if [ $? -ne 0 ]; then
        echo "Build failed? Fix that and try again, not running tests"
    else
        pushd "buildroot/${TARGET}/${STBTYPE}/LittleEndian"
            PRECMD="build_server_ip=\"${HOST_IP}\"
build_server_path=\"${PWD}\"
"
            echo "Starting Job on Test-o-Tron"
            echo -n "${PRECMD}" | python ${PYTHON_COMMANDS}/addJob.py -p "-" -n "ABR_${USER}_auto_test_job" -c "${GENERIC_TEST_NAME}" -g "CF1First" -t "${STBTYPE}"
            if [ $? -eq 0 ]; then
                echo "Job created, please wait for it to finish"
            fi
        popd
    fi
else
    echo "Can't find makecomponent.sh, are you in the right directory?"
fi




