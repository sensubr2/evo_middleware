#!/bin/bash
set -u

PYTHON_COMMANDS="${HOME}/testotron"
GENERIC_TEST_NAME="ABR_generic_auto_test_cmd"

python ${PYTHON_COMMANDS}/deleteJob.py -j $1
python ${PYTHON_COMMANDS}/deleteCommand.py -n "${GENERIC_TEST_NAME}"
