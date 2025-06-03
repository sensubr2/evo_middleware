
#############################################################################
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
#  File Name    :  CMakeList.txt
#  Version      :
#  Type of file :  CMakefile
#  Description  :  Script to execute L1 Test docs generation using sphinx
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
cmake_minimum_required(VERSION 3.8)


add_custom_target(docs ALL
   COMMAND ${CMAKE_COMMAND} -E env
        PROJECT_SOURCE_DIR=${PROJECT_SOURCE_DIR}
        COMPONENT_NAME=${COMPONENT}
        bash ${PROJECT_SOURCE_DIR}/scripts/docs_build.sh
    COMMAND ${CMAKE_COMMAND} -E echo "Documentation build completed."
    COMMENT "Setting up documentation environment and generating html from .rst"
    VERBATIM)

