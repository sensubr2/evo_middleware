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
#  File Name    :  libraries.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the files 'process.mk' and
#                  'library.mk'.
#
#                  In the makefile for a process or library, the required
#                  'input' libraries are identified by the variable
#                  'COMPONENT_SOURCE_LIBRARIES'. This file
#                  (libraries.mk) is used to build the libraries if
#                  required.
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
#
#  Modification History
#  --------------------
#  KHarper 23/Sep/05 If there is a libraries.mk in the project directory
#                    it will be included, and the information for libraries in
#                    this file ($(NDS_ROOT)/libraries.mk) will not be used.
#
#                    Also, if a component makefile defines
#                    COMPONENT_SOURCE_LIBRARIES, include a local
#                    libraries.mk if it exists.
#
# $Revision: 1.50 $$Author: gardnerd $$Date: 2005/11/04 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                       library names.
##############################################################################


COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

LIBRARIES_MAKEDIR_http_api := $(LIBRARIES_MAKEDIR_mhc_http_wrapper)/src/http/src/
LIBRARIES_OUTDIR_http_api := $(LIBRARIES_MAKEDIR_mhc_http_wrapper)/src/http_api

LIBRARIES_MAKEDIR_http_curl := $(LIBRARIES_MAKEDIR_mhc_http_wrapper)/src/lib/curl/curl_v7_57_0/src
LIBRARIES_OUTDIR_http_curl := $(LIBRARIES_MAKEDIR_mhc_http_wrapper)/src/http_curl

LIBRARIES_MAKEDIR_upset := $(LIBRARIES_MAKEDIR_mhc_http_wrapper)/src/lib/upset/src
LIBRARIES_OUTDIR_upset := $(LIBRARIES_MAKEDIR_mhc_http_wrapper)/src/upset

##############################################################################
#
#Feature to be compiled for ODCI under different FD's
#
##############################################################################

ifeq ($(FEATURE_ALL_3),used)
MHC_HTTP_WRAPPER_USES:=HTTP_LIBCURL
FEATURE_HTTP_MSG_ENCRYPTION_SUPPORT:=used
endif

