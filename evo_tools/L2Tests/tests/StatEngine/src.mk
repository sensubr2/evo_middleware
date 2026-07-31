##############################################################################
#  Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  CMake source list
#  Description  :  All StatEngine component source files to compile for L2.
#                  Mirrors engine/StatEngine/src.mk (non-TLV path).
#
##############################################################################

set( SOURCE_FILES
    ${SRC_FILE_OFFSET}/StatEngine/code/hp/platform/mw/src/secore.c
    ${SRC_FILE_OFFSET}/StatEngine/code/hp/platform/mw/src/sepersistentstore.c
    ${SRC_FILE_OFFSET}/StatEngine/code/hp/platform/mw/src/sehpquery.c
    ${SRC_FILE_OFFSET}/StatEngine/code/hp/platform/mw/src/senvramservices.c
    ${SRC_FILE_OFFSET}/StatEngine/code/hp/platform/mw/src/seffsservices.c
    ${SRC_FILE_OFFSET}/StatEngine/code/hp/platform/mw/src/setimer.c
    ${SRC_FILE_OFFSET}/StatEngine/code/seservices/src/sefeeder.c
    ${SRC_FILE_OFFSET}/StatEngine/code/seservices/src/seinit.c
    ${SRC_FILE_OFFSET}/StatEngine/code/seservices/src/sedbm.c
    ${SRC_FILE_OFFSET}/StatEngine/code/seservices/src/sequery.c
    ${SRC_FILE_OFFSET}/StatEngine/code/seservices/src/seconfig.c
    ${SRC_FILE_OFFSET}/StatEngine/code/seservices/src/seutil.c
    ${SRC_FILE_OFFSET}/StatEngine/code/seservices/src/feed.c
)

###################
# End of Makefile #
###################
