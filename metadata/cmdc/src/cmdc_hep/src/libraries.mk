#############################################################################
#  Copyright (c) 2012  : NDS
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

endif
