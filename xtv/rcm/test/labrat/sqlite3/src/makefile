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
#  Description  :  Script to compile media_services MCM library component C
#                  sources - mock version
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################
COMPONENTS_DIR:=../../../../../

include src.mk

#************************************************************************
# ONLY THE VARIABLES IN THE SECTION BELOW THIS LINE MAY BE EDITED
#************************************************************************

#*********************************************************
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := sqlite3__rcm

#*********************************************************
# Compiler defines for this component
#*********************************************************
COMPONENT_CC_DEFINES := OS_UNIX 
COMPONENT_CC_DEFINES += NO_TCL
COMPONENT_CC_DEFINES += NO_GETTOD
COMPONENT_CC_DEFINES += SQLITE_OMIT_LOAD_EXTENSION 
COMPONENT_CC_DEFINES += THREADSAFE=1
COMPONENT_CC_DEFINES += POSIX_SUBSET 
COMPONENT_CC_DEFINES += POSIX_SUBSET_FILE_LOCK_NOT_IMPLEMENTED
COMPONENT_CC_DEFINES += SQLITE_INT64_TYPE

#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS := . ../inc ../../inc

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(COMPONENTS_DIR)/$(XTV_PATH)/xtvser/rcm/rcm_libraries.mk
include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


