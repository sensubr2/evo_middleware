#############################################################################
#  Copyright (c) 2023  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  iris_debug_defines.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define compiler debug options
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
#
##############################################################################
# Need to add required MW components debug based on IRIS_LOGS
ifeq (on, $(IRIS_LOGS))
    DEBUG_LEVEL_iris-wrapper-evo:=debug
    DEBUG_LEVEL_dai-sdk-evo:=debug
else
    DEBUG_LEVEL_iris-wrapper-evo:=release
    DEBUG_LEVEL_dai-sdk-evo:=release
endif
