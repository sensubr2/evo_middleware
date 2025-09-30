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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to specify path to makefile of all test specific
#                  sub-libraries.
#                  Only 'pc' standalone build system currently supported.
#                  This file is imported by test makefile.
#
##############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  LIBRARIES_DIR_$(SUB-LIBRARY-NAME)    Path to makefile of MPL sub-libraries.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#
##############################################################################

#********************************************************************
# path to makefile of iris-impl test sub-modules/sub-libraries
#********************************************************************
# 'test' path relative to 'iris-impl' root directory
IRIS_IMPL_TEST_REL_DIR := test

override LIBRARIES_DIR_cunit := $(IRIS_IMPL_TEST_REL_DIR)/deps/cunit/v2_1_3/src
override LIBRARIES_DIR_irisw-mwif-and-cdi-mock := $(IRIS_IMPL_TEST_REL_DIR)/irisw-mwif-and-cdi-mock
override LIBRARIES_DIR_irisw-iris-sdk-mock := $(IRIS_IMPL_TEST_REL_DIR)/irisw-iris-sdk-mock