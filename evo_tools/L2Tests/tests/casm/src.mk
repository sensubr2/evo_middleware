##############################################################################
# Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Description  :  Compile-time source files for casm L2 component tests.
#                  Includes mandatory casm core/code and app/code source files.
#
##############################################################################
set( SOURCE_FILES
    # casm version
    ${SRC_FILE_OFFSET}/casm_version.c
    # core/code mandatory files (from security/casm/core/code/src.mk)
    ${SRC_FILE_OFFSET}/core/code/ca_diags.c
    ${SRC_FILE_OFFSET}/core/code/casmtask.c
    ${SRC_FILE_OFFSET}/core/code/data.c
    ${SRC_FILE_OFFSET}/core/code/font.c
    ${SRC_FILE_OFFSET}/core/code/fprnt.c
    ${SRC_FILE_OFFSET}/core/code/init.c
    ${SRC_FILE_OFFSET}/core/code/misc.c
    ${SRC_FILE_OFFSET}/core/code/cacore.c
    ${SRC_FILE_OFFSET}/core/code/mem.c
    ${SRC_FILE_OFFSET}/core/code/n3t007.c
    ${SRC_FILE_OFFSET}/core/code/ndsibip.c
    ${SRC_FILE_OFFSET}/core/code/pmtclass.c
    ${SRC_FILE_OFFSET}/core/code/utils.c
    ${SRC_FILE_OFFSET}/core/code/ver_i_nl.c
    ${SRC_FILE_OFFSET}/core/code/ca_card.c
    ${SRC_FILE_OFFSET}/core/code/casmott.c
    ${SRC_FILE_OFFSET}/core/code/ca_crypto.c
    ${SRC_FILE_OFFSET}/core/code/mpeg_dvb.c
    # app/code mandatory files (from security/casm/app/code/src.mk)
    ${SRC_FILE_OFFSET}/app/code/caerr.c
    ${SRC_FILE_OFFSET}/app/code/camsg.c
    ${SRC_FILE_OFFSET}/app/code/caapi.c
    ${SRC_FILE_OFFSET}/app/code/caemailapi.c
    ${SRC_FILE_OFFSET}/app/code/cachain.c
    ${SRC_FILE_OFFSET}/app/code/caciapi.c
    ${SRC_FILE_OFFSET}/app/code/caconfig.c
    ${SRC_FILE_OFFSET}/app/code/caemail.c
    ${SRC_FILE_OFFSET}/app/code/caoshndl.c
    ${SRC_FILE_OFFSET}/app/code/cappvacc.c
    ${SRC_FILE_OFFSET}/app/code/cappvapi.c
    ${SRC_FILE_OFFSET}/app/code/cappvevd.c
    ${SRC_FILE_OFFSET}/app/code/cappvevh.c
    ${SRC_FILE_OFFSET}/app/code/cappvopt.c
    ${SRC_FILE_OFFSET}/app/code/caprice.c
    ${SRC_FILE_OFFSET}/app/code/catable.c
    ${SRC_FILE_OFFSET}/app/code/causer.c
    ${SRC_FILE_OFFSET}/app/code/cautil.c
)
###################
# End of Makefile #
###################
