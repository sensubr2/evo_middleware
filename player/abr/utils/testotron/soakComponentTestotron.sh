#!/bin/bash
set -u

CMD_USERNAME='rutlandp'
CMD_EMAIL='prutland@cisco.com'

HOST_IP=`/sbin/ifconfig eth0 | awk '/addr:(\w)/ {print $2}' | awk -F":" '{print $2}'`
PYTHON_COMMANDS="${HOME}/testotron"
GENERIC_TEST_NAME="ABR_generic_soak_component_test_cmd"
TARGET=fupd-pac0302
STBTYPE=FUSION_PACE865_BCM7335_LNUX_01
SOAK_TEST_FOLDER=soakComponentTestOutput

# run time in minutes (approx)
SOAK_EXPECTED_RUN_TIME_PER_PASS=60
# target run time in minutes
SOAK_TARGET_RUN_TIME=6000
SOAK_PASSES_PER_SHARD=20

SOAK_EXPECTED_RUN_TIME_PER_SHARD=$((${SOAK_EXPECTED_RUN_TIME_PER_PASS} * ${SOAK_PASSES_PER_SHARD}))
SOAK_TARGET_SHARD_NUM=$((${SOAK_TARGET_RUN_TIME}/${SOAK_EXPECTED_RUN_TIME_PER_SHARD}))
if [ $SOAK_TARGET_SHARD_NUM -eq 0 ]; then
    SOAK_TARGET_SHARD_NUM=1
fi

# check if generic cmd exists
${PYTHON_COMMANDS}/findCommand.py -n "${GENERIC_TEST_NAME}"
if [ $? -ne 0 ]; then
# if not, add generic command
    echo "creating generic command ${GENERIC_TEST_NAME}"
    GENERIC_TEST_CMD="mkdir /host
mount -o nolock \${build_server_ip}:\${build_server_path} /host
ulimit -c unlimited
echo \"Running ABR Soak Component Test shard \${soak_test_shard}\"
mkdir -p \"/host/\${soak_test_results}\"
pushd /host/ComponentTests
for i in \$(seq \${soak_test_first_run} 1 \${soak_test_last_run}); do 
  echo \"Test pass \$i\"
  ./ComponentTests --gtest_output=xml:/host/\${soak_test_results}/xml_log\$i > /host/\${soak_test_results}/test_log\$i 2>&1; 
  sleep 1
done
popd
"
    echo -n "${GENERIC_TEST_CMD}" | ${PYTHON_COMMANDS}/addCommand.py -n "${GENERIC_TEST_NAME}" -t 1440 -u ${CMD_USERNAME} -e ${CMD_EMAIL} || exit 1
else
    echo "Found generic command ${GENERIC_TEST_NAME}"
fi

if [ -e makecomponent.sh ]; then
    if [ -d "buildroot/${TARGET}/${STBTYPE}/LittleEndian" ]; then
        echo "Running soak component test on Test-o-Tron"
    else
        echo "Building ABR component and running soak component test on Test-o-Tron"
        ./makecomponent.sh --target ${TARGET}
        if [ $? -ne 0 ]; then
            echo "Build failed? Fix that and try again, not running tests"
            exit 1
        fi
    fi

    echo "Doing ${SOAK_TARGET_SHARD_NUM} shards of ${SOAK_PASSES_PER_SHARD} passes each"
    LAST_SHARD_NUM=$((${SOAK_TARGET_SHARD_NUM} - 1))
    pushd "buildroot/${TARGET}/${STBTYPE}/LittleEndian"
        echo "setting up soak test results in ${PWD}/${SOAK_TEST_FOLDER}"
        rm -rf ${SOAK_TEST_FOLDER}
        mkdir ${SOAK_TEST_FOLDER}
        echo "$((${SOAK_TARGET_SHARD_NUM}*${SOAK_PASSES_PER_SHARD} - 1))" > ${SOAK_TEST_FOLDER}/lastTestNum
        for i in $(seq 0 1 ${LAST_SHARD_NUM} ); do 
            FIRST_TEST_NUM=$(($i*${SOAK_PASSES_PER_SHARD}))
            LAST_TEST_NUM=$(($i*${SOAK_PASSES_PER_SHARD} + ${SOAK_PASSES_PER_SHARD} - 1))
            PRECMD="build_server_ip=\"${HOST_IP}\"
build_server_path=\"${PWD}\"
soak_test_shard=$i
soak_test_results=${SOAK_TEST_FOLDER}
soak_test_runs=${SOAK_PASSES_PER_SHARD}
soak_test_first_run=${FIRST_TEST_NUM}
soak_test_last_run=${LAST_TEST_NUM}
"
            echo "Starting Job ABR_${USER}_soak_component_test_job_$i on Test-o-Tron"
            echo -n "${PRECMD}" | ${PYTHON_COMMANDS}/addJob.py -p "-" -n "ABR_${USER}_soak_component_test_job_$i" -c "${GENERIC_TEST_NAME}" -g "CF1First" -t "${STBTYPE}"
            if [ $? -eq 0 ]; then
                echo "Job created, please wait for it to finish"
            fi
        done
    popd

    CALC_RUNTIME=$((${SOAK_TARGET_SHARD_NUM} * ${SOAK_PASSES_PER_SHARD} * ${SOAK_EXPECTED_RUN_TIME_PER_PASS}))
    echo "Doing ${SOAK_TARGET_SHARD_NUM} shards of ${SOAK_PASSES_PER_SHARD} passes each, should take about ${CALC_RUNTIME} minutes"
else
    echo "Can't find makecomponent.sh, are you in the right directory?"
fi




