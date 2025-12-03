#############################################################################
#  Copyright (c) 2021  : SYNAMEDIA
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
#  Name                                 Description
#  ----                                 -----------
#  LIBRARIES_DIR_$(SUB-LIBRARY-NAME)    Path to makefile of sub-library.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#
##############################################################################

#***************************************************************
# path to makefile of iris-impl sub-modules/sub-libraries
#***************************************************************
# 'src' path relative to 'iris-impl' root directory
IRIS_IMPL_SRC_DIR := src

override LIBRARIES_DIR_iris-impl-utils := $(IRIS_IMPL_SRC_DIR)/iris-impl-utils
override LIBRARIES_DIR_iris-impl-api := $(IRIS_IMPL_SRC_DIR)/iris-impl-api

override LIBRARIES_DIR_iris-mpl-live := $(IRIS_IMPL_SRC_DIR)/iris-mpl/iris-mpl-live

override LIBRARIES_DIR_iris-mpl-baseinfra         := $(IRIS_IMPL_SRC_DIR)/iris-mpl/iris-mpl-baseinfra

override LIBRARIES_DIR_iris-mpl-data         := $(IRIS_IMPL_SRC_DIR)/iris-mpl/iris-mpl-data

override LIBRARIES_DIR_iris-mpl-event         := $(IRIS_IMPL_SRC_DIR)/iris-mpl/iris-mpl-event

override LIBRARIES_DIR_iris-mpl-internal-api-stub  := $(IRIS_IMPL_SRC_DIR)/iris-mpl/iris-mpl-internal-api-stub

override LIBRARIES_DIR_iris-test-framework  := $(IRIS_IMPL_SRC_DIR)/iris-test-framework

ifeq ($(IRIS_IP_SUPPORT),used)
override LIBRARIES_DIR_iris-mpl-ip := $(IRIS_IMPL_SRC_DIR)/iris-mpl/iris-mpl-ip
endif

#***************************************************************
# include file defining LIBRARIES_INCDIR_* paths which point to
# path containing CORE middleware headers
# Only required for PC standalone build system. EVO build system
# will internally take care of providing LIBRARIES_INCDIR_*.
#***************************************************************
-include $(DEPENDENT_LIBRARIES_PATH)

