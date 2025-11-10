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


# Build local sub-components

# Fusion Source
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
LIBRARIES_MAKEDIR_cmdc_response := misc_libraries/cmdc/src/cmdc_response
LIBRARIES_OUTDIR_cmdc_response := misc_libraries/cmdc/src/cmdc_response

LIBRARIES_MAKEDIR_cmdc_hep := misc_libraries/cmdc/src/cmdc_hep/src
LIBRARIES_OUTDIR_cmdc_hep := misc_libraries/cmdc/src/cmdc_hep

LIBRARIES_MAKEDIR_thirdparty_CJSON := misc_libraries/cmdc/src/cmdc_response/third_party_code/CJSON
LIBRARIES_OUTDIR_thirdparty_CJSON := misc_libraries/cmdc/src/cmdc_response/third_party_code/CJSON
# Evolution Source
else

include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

	LIBRARIES_MAKEDIR_cmdc_response := $(LIBRARIES_SRCDIR_cmdc)/src/cmdc_response
	LIBRARIES_OUTDIR_cmdc_response := $(LIBRARIES_SRCDIR_cmdc)/src/cmdc_response

	LIBRARIES_MAKEDIR_cmdc_hep := $(LIBRARIES_SRCDIR_cmdc)/src/cmdc_hep/src
	LIBRARIES_OUTDIR_cmdc_hep := $(LIBRARIES_SRCDIR_cmdc)/src/cmdc_hep
	
	LIBRARIES_MAKEDIR_thirdparty_CJSON := $(LIBRARIES_SRCDIR_cmdc)/src/cmdc_response/third_party_code/CJSON
	LIBRARIES_OUTDIR_thirdparty_CJSON := $(LIBRARIES_SRCDIR_cmdc)/src/cmdc_response/third_party_code/CJSON
endif
