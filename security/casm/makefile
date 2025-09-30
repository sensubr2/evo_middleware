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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  Script to compile smp component C sources
#                  and libraries into an executable.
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
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component process
#  COMPONENT_INCLUDE_PATHS              Include path for header files used by
#                                       this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  NDS_BUILD_TYPE_TMP_INITAL            Initial of build type
#  NDS_BUILD_TYPE_TMP                   Type of build
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#  RCS_ID_STR
#
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_BUILD_TYPE                       Type of build
#  CASM_VERSION                         CASM version number
#  CASMPREFIX                           CASMX prefix
#  CUSTOMER_ID                          Used as part of CASM - but might be used
#                                       by other components in the future.
#  PLATFORM_IDENTIFIER                  What chipset is being compiled
#  NDS_ROOT                             Root of cygwin drive
#
##############################################################################
#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENTS_DIR:= $(NDS_ROOT)/components
SOURCE_LOCATION:=$(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_casm)
SOURCE_OFFSET:=


#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := casm
#*********************************************************
# Compiler defines for this component - common
#*********************************************************
include casm_defines.mk
include casm_include_paths.mk
include src.mk

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################

