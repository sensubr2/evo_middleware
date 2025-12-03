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
#  Description  :  Script to specify path to makefile of all sub-libraries/
#                  modules of this component.
#                  The paths are build system specific so this file is build
#                  system specific.
#                  Used by toplevel makefile and sub-library makefiles.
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
#  Name                                  Description
#  ----                                  -----------
#  LIBRARIES_MAKEDIR_$(SUB-LIBRARY-NAME) Path to makefile of sub-library.
#  LIBRARIES_OUTDIR_$(SUB-LIBRARY-NAME)  Path to build output directory for this
#                                        sub-library.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                  Description
#  ----                                  -----------
#
##############################################################################

#***************************************************************
# path to makefile of iris-impl sub-modules/sub-libraries
#***************************************************************
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

# In evo build system, we need path to 'src' relative to 'build_system/components' directory
IRIS_IMPL_REL_DIR := $(LIBRARIES_SRCDIR_iris-wrapper-evo)
IRIS_IMPL_SRC_REL_DIR := $(LIBRARIES_SRCDIR_iris-wrapper-evo)/src
IRIS_IMPL_OUT_DIR := $(LIBRARIES_SRCDIR_iris-wrapper-evo)

LIBRARIES_MAKEDIR_iris-impl-utils := $(IRIS_IMPL_SRC_REL_DIR)/iris-impl-utils
LIBRARIES_OUTDIR_iris-impl-utils := $(IRIS_IMPL_OUT_DIR)/iris-impl-utils

LIBRARIES_MAKEDIR_iris-impl-api := $(IRIS_IMPL_SRC_REL_DIR)/iris-impl-api
LIBRARIES_OUTDIR_iris-impl-api := $(IRIS_IMPL_OUT_DIR)/iris-impl-api

LIBRARIES_MAKEDIR_iris-mpl-live := $(IRIS_IMPL_SRC_REL_DIR)/iris-mpl/iris-mpl-live
LIBRARIES_OUTDIR_iris-mpl-live := $(IRIS_IMPL_OUT_DIR)/iris-mpl/iris-mpl-live

LIBRARIES_MAKEDIR_iris-mpl-baseinfra := $(IRIS_IMPL_SRC_REL_DIR)/iris-mpl/iris-mpl-baseinfra
LIBRARIES_OUTDIR_iris-mpl-baseinfra := $(IRIS_IMPL_OUT_DIR)/iris-mpl/iris-mpl-baseinfra

LIBRARIES_MAKEDIR_iris-mpl-data := $(IRIS_IMPL_SRC_REL_DIR)/iris-mpl/iris-mpl-data
LIBRARIES_OUTDIR_iris-mpl-data := $(IRIS_IMPL_OUT_DIR)/iris-mpl/iris-mpl-data

LIBRARIES_MAKEDIR_iris-mpl-event := $(IRIS_IMPL_SRC_REL_DIR)/iris-mpl/iris-mpl-event
LIBRARIES_OUTDIR_iris-mpl-event := $(IRIS_IMPL_OUT_DIR)/iris-mpl/iris-mpl-event

LIBRARIES_MAKEDIR_iris-mpl-internal-api-stub := $(IRIS_IMPL_SRC_REL_DIR)/iris-mpl/iris-mpl-internal-api-stub
LIBRARIES_OUTDIR_iris-mpl-internal-api-stub := $(IRIS_IMPL_OUT_DIR)/iris-mpl/iris-mpl-internal-api-stub

LIBRARIES_MAKEDIR_iris-test-framework := $(IRIS_IMPL_SRC_REL_DIR)/iris-test-framework
LIBRARIES_OUTDIR_iris-test-framework := $(IRIS_IMPL_OUT_DIR)/iris-test-framework

LIBRARIES_MAKEDIR_iris-mpl-ip := $(IRIS_IMPL_SRC_REL_DIR)/iris-mpl/iris-mpl-ip
LIBRARIES_OUTDIR_iris-mpl-ip := $(IRIS_IMPL_OUT_DIR)/iris-mpl/iris-mpl-ip

# Include 'iris-plugin' dependency to build 'stub' MPL if needed and for
# post process steps such as copy 'dai-diag.cfg' and build 'kthread-booster'
LIBRARIES_MAKEDIR_iris-plugin-evo := $(IRIS_IMPL_REL_DIR)/$(LIBIRIS_PLUGINS_REL_TO_IMPL_DIR)/build
LIBRARIES_OUTDIR_iris-plugin-evo := $(IRIS_IMPL_OUT_DIR)/$(LIBIRIS_PLUGINS_REL_TO_IMPL_DIR)

