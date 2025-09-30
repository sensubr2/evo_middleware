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
#  Description  :  Script to define C source files for compiling HTTP Wrapper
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

ifeq ($(MHC_HTTP_WRAPPER_USES),HTTP_LIBCURL)
COMPONENT_C_FILES+=http_api.c
COMPONENT_C_FILES+=http_mem.c
COMPONENT_C_FILES+=http_conv.c
COMPONENT_C_FILES+=http_cmn_su.c
COMPONENT_C_FILES+=http_int.c
COMPONENT_C_FILES+=http_async_int.c
COMPONENT_C_FILES+=http_async_ext.c
COMPONENT_C_FILES+=http_async_thr.c
COMPONENT_C_FILES+=http_api_async.c
COMPONENT_C_FILES+=http_scheduler.c
COMPONENT_C_FILES+=http_port.c
COMPONENT_C_FILES+=http_libcurl.c

ifeq ($(FEATURE_HTTP_MSG_ENCRYPTION_SUPPORT),used)
COMPONENT_C_FILES+=http_sac.c
COMPONENT_C_FILES+=http_sac_utils.c
COMPONENT_C_FILES+=http_sac_multipart.c
COMPONENT_C_FILES+=http_sac_ca_drm.c
COMPONENT_C_FILES+=http_sac_accessors.c
endif

else
COMPONENT_C_FILES+=http_wrapper_ofs.c
endif

#COMPONENT_GCOV_C_FILES:=$(COMPONENT_C_FILES)

#COMPONENT_LINT_C_FILES:=$(COMPONENT_C_FILES)

###################
# End of Makefile #
###################
