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
#  Description  :  Script to define C source files for compiling NF testsuite files.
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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

COMPONENT_C_FILES+=netfrontadaptationlayer/testsuite/code/droid/nftestsuite.c
COMPONENT_C_FILES+=netfrontadaptationlayer/testsuite/code/cunit/nfmptest.c
COMPONENT_C_FILES+=netfrontadaptationlayer/testsuite/code/cunit/nfanimagiktest.c
COMPONENT_C_FILES+=netfrontadaptationlayer/testsuite/code/cunit/nfcanvastest.c

###################
# End of Makefile #
###################
