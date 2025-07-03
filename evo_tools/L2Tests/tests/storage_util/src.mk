#############################################################################
#  Copyright (c) 2005  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
# 
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of "*.c" & "*.cpp" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SRC_FILE_OFFSET                        Offset from the source location
#
##############################################################################

set( SOURCE_FILES
    ${SRC_FILE_OFFSET}/code/storage_util/storage_version.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvram_tlv.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmap.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/tlvmapper/tlvmap.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/storage_api.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/storage_config.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvutil.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvrecover.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvreset.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/flash/code/storage_ffs.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/tlvmapper/${CUSTOMER}/${TARGET}/custommap.c
)
###################
# End of Makefile #
###################