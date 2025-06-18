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

    # Feature based sources
    # FEATURE_EPGE_NVRAM_TLV_FORMAT
    $<$<STREQUAL:${FEATURE_EPGE_NVRAM_TLV_FORMAT},used>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvram_tlv.c>
    $<$<STREQUAL:${FEATURE_EPGE_NVRAM_TLV_FORMAT},used>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmap.c>
    $<$<AND:$<STREQUAL:${FEATURE_EPGE_NVRAM_TLV_FORMAT},used>,$<BOOL:${EPGE_TLV_NVRAM_MAPPER}>>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/tlvmapper/tlvmap.c>

    # Else branch for FEATURE_EPGE_NVRAM_TLV_FORMAT
    # $<$<NOT:$<STREQUAL:${FEATURE_EPGE_NVRAM_TLV_FORMAT},used>>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvram.c>
    # $<$<NOT:$<STREQUAL:${FEATURE_EPGE_NVRAM_TLV_FORMAT},used>>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/engnvmapper.c>
    # $<$<NOT:$<STREQUAL:${FEATURE_EPGE_NVRAM_TLV_FORMAT},used>>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/nvrammapper.c>
    $<$<AND:$<NOT:$<STREQUAL:${FEATURE_EPGE_NVRAM_TLV_FORMAT},used>>,$<STREQUAL:${FEATURE_EPGE_NVRAM_MAPPER},used>>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/jepgnvmapper/jepgnvmapper.c>

    # Always included sources
    ${SRC_FILE_OFFSET}/code/storage_util/src/storage_api.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/storage_config.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvutil.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvrecover.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvreset.c
    ${SRC_FILE_OFFSET}/code/storage_util/src/flash/code/storage_ffs.c

    # Customer specific sources
    $<$<STREQUAL:${CUSTOMER},HATHWAY>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/jepgnvmapper/legacy/jnvmap_hath.c>
    $<$<STREQUAL:${CUSTOMER},HATHWAY>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/nonjepgnvmapper/hathway/nonjepgnvmapper.c>
    $<$<STREQUAL:${CUSTOMER},DENZapper>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/jepgnvmapper/legacy/jnvmap_den.c>
    $<$<STREQUAL:${CUSTOMER},Akado>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/jepgnvmapper/legacy/jnvmap_akado.c>
    $<$<STREQUAL:${CUSTOMER_CONFIG},GETSDPVR>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/nonjepgnvmapper/get_sdpvr/nonjepgnvmapper.c>
    $<$<STREQUAL:${CUSTOMER},DBSSDPVR>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/nvmapper/nonjepgnvmapper/dbs_sdpvr/nonjepgnvmapper.c>
    $<$<STREQUAL:${FEATURE_EPGE_CUSTOM_NVRAM_MAPPER},used>:${SRC_FILE_OFFSET}/code/storage_util/src/nvram/code/tlvmapper/${CUSTOMER}/${TARGET}/custommap.c>
)
###################
# End of Makefile #
###################