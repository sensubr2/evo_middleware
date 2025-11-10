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
#  Description  :  builder of RMF Server library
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

#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
-include $(NDS_ROOT)/projects/$(CUSTOMER)/defines.mk

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_DIR  := $(NDS_ROOT)/components
COMPONENT_NAME := rnc_mqtt


ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/ns_libraries.mk
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/libraries.mk
include $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/gen/common_defs.mk
endif

include src.mk
NDS_CODE_ORIGIN=TI

#*********************************************************
# List of make config flags
#*********************************************************
COMPONENT_CC_DEFINES += HAVE_SNPRINTF HAVE_VSNPRINTF

COMPONENT_CC_DEFINES += linux

ifeq ($(SAFEC_LIB_SUPPORT), used)
COMPONENT_CC_DEFINES+= ENABLE_SAFEC_LIB_SUPPORT
endif


#*********************************************************
# Libraries (identified by a logical name) that this
# component needs to link into a final executable.
#*********************************************************

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
#RNC Integration
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/mqtt

#coreMQTT
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/mqtt/libraries/standard/coreMQTT/source/include/
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/mqtt/libraries/standard/coreMQTT/source/interface/

#platform\posix\transport\include\openssl_posix.h
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/mqtt/platform/include
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/mqtt/platform/posix/transport/include

#libraries\standard\backoffAlgorithm\source\include\backoff_algorithm.h
COMPONENT_INCLUDE_PATHS += $(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/mqtt/libraries/standard/backoffAlgorithm/source/include

#libOpenSSL
COMPONENT_INCLUDE_PATHS+=$(VOB_ROOT)/$(LIBRARIES_SRCDIR_MHC_SSL)/libs/$(SSL_VERSION)/out/$(NDS_PLATFORM)/include

#SG Connection, Getting Topics and client Certificates
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/nwm/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/proxy/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/core/proxy/src/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_SRCDIR_vws)/platform/evo/utils/inc
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_mhc_http_wrapper)
COMPONENT_INCLUDE_PATHS+=$(COMPONENTS_DIR)/$(LIBRARIES_INCDIR_common_utils_http_client)
endif

ifeq ($(IVP_MQTT_MIL_DEBUG), on)
COMPONENT_CC_DEFINES+= ENABLE_MQTT_MIL_DEBUG
endif

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk

###################
# End of makefile #
###################


