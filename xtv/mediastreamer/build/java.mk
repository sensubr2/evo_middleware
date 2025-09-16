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
#  File Name    :  java.mk
#  Version      :  
#  Type of file :  makefile
#  Project      :  
#  Description  :  makefile common to all java component builds.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
#
#  Symbols defined in this script
#  ---------------------------------
#  Name                             Description
#  ----                             -----------
#  LOCAL_COMPONENT_OUTPUT_PATH      The path where products of the java build go.
#
#  Symbols imported into this script
#  ------------------------------
#  Name                             Description
#  ----                             -----------
#  NDS_BUILD_ROOT                   Root of build directory
#  NDS_PLATFORM                     Name of platform
#
##############################################################################

# Construct the component output path.

LOCAL_COMPONENT_OUTPUT_PATH := $(NDS_BUILD_ROOT)/$(NDS_PLATFORM)/components/$(COMPONENT_OUTPUT_PATH)

# This target will cause ant to run the build.xml file in the component source 
# directory (where the component makefile is located).
# The build variable is passed in, overriding the value in build.xml.

.PHONY: all
all::
	ant -v -Dbuild_output=${LOCAL_COMPONENT_OUTPUT_PATH}

##################################################################
# End of File.
##################################################################
