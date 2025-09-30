#############################################################################
#  Copyright (c) 2022  : Synamedia Ltd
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
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#
##############################################################################

LOCAL_MSG:= ************ IRIS-MPL-IP implementation files *************

COMPONENT_C_FILES :=

$(call WARNING, LOCAL_MSG)

ifeq ($(IRIS_IP_SUPPORT),used)

ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-ip-nwm),platform)
COMPONENT_C_FILES += iris-mpl-nwm.c
endif

ifeq ($(ENABLE_IRIS_MPL_HTTP_WRAPPER),used)
ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-ip-http-wrapper),platform)
COMPONENT_C_FILES += iris-mpl-http-wrapper.c
endif
endif

ifeq ($(ENABLE_IRIS_MPL_XML_PARSER),used)
ifeq ($(MPL_LIBRARY_IMPL_iris-mpl-ip-xml-parser),platform)
COMPONENT_C_FILES += iris-mpl-xml-parser.c
endif
endif

endif

###################
# End of Makefile #
###################
