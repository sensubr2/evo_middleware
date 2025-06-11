##############################################################################
#Copyright (c) Synamedia Limited 2025
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
##############################################################################
#
#  File Name    :  CMakeLists.txt
#  Version      :
#  Type of file :  CMakefile
#  Description  :  Script to execute L1 Test coverage and code stats scripts
#  Usage Ex: cmake .. -DCOMPONENT=<component_name> -DRUN_UTILS_SCRIPTS=OFF
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
cmake_minimum_required(VERSION 3.8)

if(RUN_UTILS_SCRIPTS)
add_custom_target(utils ALL
    COMMAND ${CMAKE_COMMAND} -E env
        bash ${PROJECT_SOURCE_DIR}/utils/scripts/gcov_collect_and_report.sh
    COMMAND ${CMAKE_COMMAND} -E env
        bash ${PROJECT_SOURCE_DIR}/utils/scripts/cloc_components.sh
    COMMAND ${CMAKE_COMMAND} -E env
        bash ${PROJECT_SOURCE_DIR}/utils/scripts/Consolidated_Script_Final.sh
    COMMAND ${CMAKE_COMMAND} -E echo "L1 Test coverage and code stats scripts completed."
    COMMENT "Running coverage, code stats, and consolidation scripts in order"
    VERBATIM
)
endif()