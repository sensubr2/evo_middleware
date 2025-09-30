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
#  Description  :  This script sets 'MPL_LIBRARY_IMPL_$(SUB_LIB_NAME)' for each
#                  MPL sub-library. This variable is then used by the top level
#                  iris-impl makefile to decide which implementation to build
#                  for each of these interfaces. Each sub-library implements
#                  an MPL interface layer.
#                  IRIS_2_0_MPL_IMPL_DEFAULT must be set before including
#                  this file.
#                  If we need to disable building of any implementation for a
#                  specific sub-library, remove setting of that specific var
#                  'MPL_LIBRARY_IMPL_$(SUB_LIB_NAME)'.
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
#  MPL_LIBRARY_IMPL_$(SUB_LIB_NAME)     Set to specific implmentation of the
#                                       sub-library to build. Possibles values
#                                       are 'stub' or 'posixsim' or 'platform'.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  IRIS_2_0_MPL_IMPL_DEFAULT            Default implementation to use for all
#                                       the sub-libraries if not explicitly
#                                       overrided. Possibles values are 'stub' or 'platform'
#                                       or 'posixsim'.
#
##############################################################################

# All the IRIS-SDK MPL Sub modules will be linked based on IRIS_2_0_MPL_IMPL_DEFAULT only.

IRIS_2_0_MPL_IMPL ?= platform
IRIS_2_0_MPL_IMPL_DEFAULT ?= $(IRIS_2_0_MPL_IMPL)

#**********************************************************
# MPL Baseinfra module
#**********************************************************
# Since some of the modules not implemented so make it as stub.
# Should be replaced by IRIS_MPL_IMPL_BASEINFRA once the implementation done

IRIS_MPL_IMPL_BASEINFRA ?= $(IRIS_2_0_MPL_IMPL_DEFAULT)

MPL_LIBRARY_IMPL_iris-mpl-infra-logger  := $(IRIS_MPL_IMPL_BASEINFRA)
MPL_LIBRARY_IMPL_iris-mpl-os            := $(IRIS_MPL_IMPL_BASEINFRA)
MPL_LIBRARY_IMPL_iris-mpl-mem           := stub
MPL_LIBRARY_IMPL_iris-mpl-infra-time    := $(IRIS_MPL_IMPL_BASEINFRA)
MPL_LIBRARY_IMPL_iris-mpl-sysinfo       := $(IRIS_MPL_IMPL_BASEINFRA)
MPL_LIBRARY_IMPL_iris-mpl-storage       := $(IRIS_MPL_IMPL_BASEINFRA)
MPL_LIBRARY_IMPL_iris-mpl-infra-probe   := $(IRIS_MPL_IMPL_BASEINFRA)
MPL_LIBRARY_IMPL_iris-mpl-ext-fs        := $(IRIS_MPL_IMPL_BASEINFRA)

#**********************************************************
# MPL Data acquisition module
#**********************************************************
# Once the implementation completes need to replace the stub by IRIS_2_0_MPL_IMPL_DEFAULT

IRIS_MPL_IMPL_DATA ?= $(IRIS_2_0_MPL_IMPL_DEFAULT)

MPL_LIBRARY_IMPL_iris-mpl-data-service := $(IRIS_MPL_IMPL_DATA)
MPL_LIBRARY_IMPL_iris-mpl-data-pes     := $(IRIS_MPL_IMPL_DATA)
MPL_LIBRARY_IMPL_iris-mpl-data-section := $(IRIS_MPL_IMPL_DATA)
MPL_LIBRARY_IMPL_iris-mpl-ns           := $(IRIS_MPL_IMPL_DATA)

#**********************************************************
# MPL data Live module
#**********************************************************
IRIS_MPL_IMPL_LIVE ?= $(IRIS_2_0_MPL_IMPL_DEFAULT)

MPL_LIBRARY_IMPL_iris-mpl-live        := $(IRIS_MPL_IMPL_LIVE)
MPL_LIBRARY_IMPL_iris-mpl-live-tspush := $(IRIS_MPL_IMPL_LIVE)
MPL_LIBRARY_IMPL_iris-mpl-live-tspull := $(IRIS_MPL_IMPL_LIVE)
MPL_LIBRARY_IMPL_iris-mpl-live-espull := $(IRIS_MPL_IMPL_LIVE)
MPL_LIBRARY_IMPL_iris-mpl-live-espush := $(IRIS_MPL_IMPL_LIVE)
MPL_LIBRARY_IMPL_iris-mpl-live-ext    := $(IRIS_MPL_IMPL_LIVE)

#**********************************************************
# MPL IP module
#**********************************************************
IRIS_MPL_IMPL_IP ?= $(IRIS_2_0_MPL_IMPL_DEFAULT)

MPL_LIBRARY_IMPL_iris-mpl-ip-nwm           ?= $(IRIS_MPL_IMPL_IP)
MPL_LIBRARY_IMPL_iris-mpl-ip-http-wrapper  ?= $(IRIS_MPL_IMPL_IP)
MPL_LIBRARY_IMPL_iris-mpl-ip-xml-parser    ?= $(IRIS_MPL_IMPL_IP)

