#############################################################################
#  Copyright (c) 2005  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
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
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES+=salforlx.c
COMPONENT_C_FILES+=sal.c
COMPONENT_C_FILES+=netutils.c

ifeq ($(IPV6_CUNIT_TEST),used)
COMPONENT_C_FILES+=sal_cunit/ip_test_suite_client.c
COMPONENT_C_FILES+=sal_cunit/ip_test_suite_client_nonfunc.c
COMPONENT_C_FILES+=sal_cunit/ip_test_suite_impl.c
COMPONENT_C_FILES+=sal_cunit/ip_test_suite_init.c
COMPONENT_C_FILES+=sal_cunit/ip_test_suite_server.c
endif

###################
# End of Makefile #
###################
