#!/bin/bash
set -u

CMD_USERNAME='rutlandp'

PYTHON_COMMANDS="${HOME}/testotron"
UNIT_TEST_NAME="ABR_generic_soak_unit_test_cmd"
COMPONENT_TEST_NAME="ABR_generic_soak_component_test_cmd"
TARGET=fupd-pac0302
STBTYPE=FUSION_PACE865_BCM7335_LNUX_01

SOAK_UNIT_TEST_FOLDER=soakUnitTestOutput
SOAK_COMPONENT_TEST_FOLDER=soakComponentTestOutput

pushd "buildroot/${TARGET}/${STBTYPE}/LittleEndian"
    if [ -e "${SOAK_UNIT_TEST_FOLDER}/lastTestNum" ]; then
        echo "Unit tests"
        LAST_NUM=$(cat "${SOAK_UNIT_TEST_FOLDER}/lastTestNum")
        ${PYTHON_COMMANDS}/frequency_parser.py -l ${LAST_NUM} -b "${SOAK_UNIT_TEST_FOLDER}/xml_log" | tee "${SOAK_UNIT_TEST_FOLDER}/results.txt"
    fi
    if [ -e "${SOAK_COMPONENT_TEST_FOLDER}/lastTestNum" ]; then
        echo "Component tests"
        LAST_NUM=$(cat "${SOAK_COMPONENT_TEST_FOLDER}/lastTestNum")
        ${PYTHON_COMMANDS}/frequency_parser.py -l ${LAST_NUM} -b "${SOAK_COMPONENT_TEST_FOLDER}/xml_log" | tee "${SOAK_COMPONENT_TEST_FOLDER}/results.txt"
    fi
popd