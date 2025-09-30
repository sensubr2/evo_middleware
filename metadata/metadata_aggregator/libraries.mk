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
#  Description  :  Script to compile Metadata Aggregator component C sources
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
#  COMPONENT_SOURCE_LIBRARIES           Libraries to be linked in when building
#                                       this component
#  COMPONENTS_DIR                       Component root directory
#  CORE_CONFIGURATION_DEFINES           Compiler defines configured specific to
#                                       a project
#  SOURCE_LOCATION                      Source root directory
#  SOURCE_OFFSET                        Offset from the source location
#  BUILD_TYPE                           Type of build
#  DOWNLOAD_TYPE_FOR_NAME               Download type (Background or Foreground)
#  DRIVER_INTERFACE_FOR_NAME            Driver interface name
#  COMPONENT_LIBRARY_NAME               Library name which is overwriting the
#                                       component name
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_STB                              Set top box identifier
#  NDS_ROOT                             Root of cygwin drive
#  DOWNLOAD_TYPE                        Defines the download type for this box
#  DRIVER_INTERFACE                     Interface for the driver
#  CORE_TYPE                            Core type - 'D' for debug,
#                                       'P' for production/release
#  NDS_BUILD_TYPE                       Type of build
#
##############################################################################
#This is to get the directory path listing for the different components

#**********************************************************
#Here 2 categories of feature set which includes all the
#feature compile switches used in Core.
#This is added for Continuous Integration wherein every-day
#compilation will be done for all these feature switches.
#**********************************************************

#########################
# Metadata Aggregator SUB MODULES  #
#########################

COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk


LIBRARIES_MAKEDIR_metadata_agent := $(LIBRARIES_MAKEDIR_metadata_aggregator)/metadata_agent/src
LIBRARIES_OUTDIR_metadata_agent := $(LIBRARIES_MAKEDIR_metadata_aggregator)/metadata_agent/src
LIBRARIES_INCDIR_metadata_agent := $(LIBRARIES_MAKEDIR_metadata_aggregator)/metadata_agent/inc

LIBRARIES_MAKEDIR_metadata_db_manager := $(LIBRARIES_MAKEDIR_metadata_aggregator)/metadata_db_manager/src
LIBRARIES_OUTDIR_metadata_db_manager := $(LIBRARIES_MAKEDIR_metadata_aggregator)/metadata_db_manager/src
LIBRARIES_INCDIR_metadata_db_manager := $(LIBRARIES_MAKEDIR_metadata_aggregator)/metadata_db_manager/inc

#LIBRARIES_MAKEDIR_gsa_aggreg_plugin := $(LIBRARIES_MAKEDIR_metadata_aggregator)/gsa_aggreg_plugin/src
#LIBRARIES_OUTDIR_gsa_aggreg_plugin := $(LIBRARIES_MAKEDIR_metadata_aggregator)/gsa_aggreg_plugin/src
#LIBRARIES_INCDIR_gsa_aggreg_plugin := $(LIBRARIES_MAKEDIR_metadata_aggregator)/gsa_aggreg_plugin/inc


