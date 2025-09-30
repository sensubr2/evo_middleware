#############################################################################
#  Copyright (c) 2022  : SYNAMEDIA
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
#  Description  :  C source files for iris-impl Test Functions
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
#
##############################################################################

# main()
COMPONENT_C_FILES += iris-impl-test-main.c

# suites
COMPONENT_C_FILES += iris-impl-suite-01-initterm.c
COMPONENT_C_FILES += iris-impl-suite-02-iriswlogger.c
COMPONENT_C_FILES += iris-impl-suite-03-liveevents.c
COMPONENT_C_FILES += iris-impl-suite-04-memutil.c
COMPONENT_C_FILES += iris-impl-suite-05-threadutil.c
COMPONENT_C_FILES += iris-impl-suite-05-mpltime.c
COMPONENT_C_FILES += iris-impl-testsuite-circbuf.c
COMPONENT_C_FILES += iris-impl-testsuite-pts-utils.c
COMPONENT_C_FILES += iris-impl-testsuite-watchdog.c
COMPONENT_C_FILES += iris-impl-testsuite-tspush.c
COMPONENT_C_FILES += iris-impl-testsuite-mpl-data-section.c
COMPONENT_C_FILES += iris-impl-testsuite-service-disc.c
COMPONENT_C_FILES += iris-impl-testsuite-mpl-probe.c
ifeq ($(strip $(IRIS_DATA_FILTER_ON_SCD_XCONN)),used)
COMPONENT_C_FILES += iris-impl-testsuite-mpl-data-scdxcon.c
else
COMPONENT_C_FILES += iris-impl-testsuite-mpl-data-Simple.c
endif
COMPONENT_C_FILES += iris-impl-testsuite-persist-storage.c
COMPONENT_C_FILES += iris-impl-testsuite-sysinfo.c

ifeq ($(strip $(IRIS_EXTERNAL_FS_SUPPORT)), used)
COMPONENT_C_FILES += iris-impl-testsuite-extfs.c
endif
ifeq ($(strip $(IRIS_FLASH_FS_SUPPORT)), used)
COMPONENT_C_FILES += iris-impl-testsuite-ffs.c
endif

# helpers

# mocks
COMPONENT_C_FILES += iris-impl-test-xcon-mock.c
COMPONENT_C_FILES += iris-impl-test-core-mock.c

ifeq ($(ENABLE_IRIS_MPL_IP_SUPPORT),used)
COMPONENT_C_FILES += iris-impl-testsuite-nwm.c
COMPONENT_C_FILES += iris-impl-testsuite-tenantid.c
ifeq ($(ENABLE_IRIS_MPL_HTTP_WRAPPER),used)
COMPONENT_C_FILES += iris-impl-testsuite-http-wrapper.c
endif
ifeq ($(ENABLE_IRIS_MPL_XML_PARSER),used)
COMPONENT_C_FILES += iris-impl-testsuite-xml-parser.c
endif
endif

###################
# End of Makefile #
###################
