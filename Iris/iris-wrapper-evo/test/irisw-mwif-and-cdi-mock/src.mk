#############################################################################
#  Copyright (c) 2020  : SYNAMEDIA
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
#  Description  :  C source files for CUNIT FILES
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  $(DAI_ROOT)                        Offset from the source location
#
##############################################################################


COMPONENT_C_FILES+=cmcf-systemconfig-mock.c
COMPONENT_C_FILES+=cmcf-systemtime-mock.c
COMPONENT_C_FILES+=cmcf-systemutil-mock.c
COMPONENT_C_FILES+=cmcf-systemitc-mock.c
COMPONENT_C_FILES+=fos-nds-xstd-mock.c
COMPONENT_C_FILES+=core-rtc-mock.c
COMPONENT_C_FILES+=safec-mock.c
COMPONENT_C_FILES+=cdi-proxy-mock.c
COMPONENT_C_FILES+=cdi-mock.c
COMPONENT_C_FILES+=hdi-cdi-shim-mock.c
COMPONENT_C_FILES+=core-ucos-mock.c
COMPONENT_C_FILES+=core-dbman-mock.c
COMPONENT_C_FILES += api_4_0_mock.c
COMPONENT_C_FILES += rnc-mock.c
COMPONENT_C_FILES += storageutil-mock.c
COMPONENT_C_FILES += api_ca_mock.c
ifeq ($(strip $(IRIS_DATA_FILTER_ON_SCD_XCONN)),used)
COMPONENT_C_FILES+=core-xcon-resmon-mock.c
endif

COMPONENT_C_FILES += core_4_0.fff.c

ifeq ($(ENABLE_IRIS_MPL_IP_SUPPORT),used)
COMPONENT_C_FILES += dai-mw-network-mock.c
COMPONENT_C_FILES += deviceman-mock.c
COMPONENT_C_FILES += xinit-mock.c
ifeq ($(ENABLE_IRIS_MPL_HTTP_WRAPPER),used)
COMPONENT_C_FILES += dai-mw-http-mock.c
endif
ifeq ($(IRIS_IP_SUPPORT),used)
COMPONENT_C_FILES += dai-mw-xml-parser-mock.c
endif
endif
ifeq ($(IRIS_EXTERNAL_FS_SUPPORT), used)
COMPONENT_C_FILES += iris-mw-sam-mock.c
endif
###################
# End of Makefile #
###################
