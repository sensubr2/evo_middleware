#############################################################################
#  Copyright (c) 2007  : NDS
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
#  Description  :  Script to compile xtvpack component C sources into a library.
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
#  
#  
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  NDS_PROJECT                          Project name
#  NDS_BUILD_TYPE                       Type of build 
#  NDS_ROOT                             Root of cygwin drive
#  
##############################################################################
#This is to get the directory path listing for the different components
-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

COMPONENTS_DIR :=$(NDS_ROOT)/components/xtv

COMPONENT_CC_DEFINES:=

COMPONENT_NAME:=xtv
$(warning COMPONENT_LIBRARY_NAME=$(COMPONENT_LIBRARY_NAME))
COMPONENT_INCLUDE_SOURCE_LIBRARIES:=YES



ifeq ($(PMON),on)
COMPONENT_SOURCE_LIBRARIES += pmon
endif

ifeq ($(DRIVERS_API),cdi)
ifneq ($(FEATURE_NEXUS_PVR), used)
COMPONENT_SOURCE_LIBRARIES += mediastreamer
endif
endif

ifeq ($(APP), droid)
COMPONENT_SOURCE_LIBRARIES +=XTV_DROID
endif


COMPONENTS_FOR_PDL:=
ifeq ($(FEATURE_IP_PDL), used)
COMPONENTS_FOR_PDL=on
endif

ifeq ($(PDL), on)
COMPONENTS_FOR_PDL=on
endif

ifeq ($(FEATURE_PCDB_SUPPORT), used)
COMPONENTS_FOR_GSA=on
endif

ifeq ($(FEATURE_REMOTEDIAG_PANORAMA), used)
XDIAG=on
endif

ifeq ($(FEATURE_PVR_FOLDER_SUPPORT), used)
XTAG=on
endif

ifeq ($(COMPONENTS_FOR_PDL), on)
ifneq ( ,$(findstring $(DRIVERS_API), hdi hpk))
ifneq ($(FEATURE_NEXUS_PVR), used)
COMPONENT_SOURCE_LIBRARIES += mediastreamer
endif
endif
COMPONENT_SOURCE_LIBRARIES += ctm
COMPONENT_SOURCE_LIBRARIES += impexp
endif

ifeq ($(FEATURE_SAM), used)
SAM=on
endif
ifeq ($(FEATURE_MR_DVR_CLIENT), used)
SAM=on
endif
ifeq ($(FEATURE_MR_DVR_SERVER), used)
SAM=on
endif
ifeq ($(FEATURE_HDD_EXTENDER_SUPPORT), used)
SAM=on
endif
ifeq ($(FEATURE_EXT2_SUPPORT), used)
SAM=on
else
ifeq ($(FEATURE_EXT3_SUPPORT), used)
SAM=on
else
ifeq ($(FEATURE_EXT4_SUPPORT), used)
SAM=on
endif
endif
endif

COMPONENT_SOURCE_LIBRARIES += xosglue
COMPONENT_SOURCE_LIBRARIES += xdebug$(DT)

#BDL ==>
COMPONENTS_FOR_BDL:=
ifeq ($(FEATURE_BDL), used)
COMPONENTS_FOR_BDL=on
endif

ifeq ($(BDL), on)
COMPONENTS_FOR_BDL=on
endif

ifeq ($(COMPONENTS_FOR_BDL), on)
COMPONENT_SOURCE_LIBRARIES += cnpmon
COMPONENT_SOURCE_LIBRARIES += bdlmgr
COMPONENT_SOURCE_LIBRARIES += impexp
endif

#XADS comopnents are not added yet to XTV
ifeq ($(XADS), on)
COMPONENT_SOURCE_LIBRARIES += dpg
COMPONENT_SOURCE_LIBRARIES += dam
COMPONENT_SOURCE_LIBRARIES += dsm
endif
#<== BDL

ifeq ($(APP), harmg4)
COMPONENT_SOURCE_LIBRARIES += xtvlite
COMPONENT_SOURCE_LIBRARIES += xtvharm_g4_$(HARM_TYPE)
COMPONENT_SOURCE_LIBRARIES += HFL_DataMgr
COMPONENT_SOURCE_LIBRARIES += HFL_DataMgrScriptLoader
COMPONENT_SOURCE_LIBRARIES += $(XTVFS_SOURCE_LIBRARIES)
COMPONENT_SOURCE_LIBRARIES += xtvfs
COMPONENT_SOURCE_LIBRARIES += mdi
COMPONENT_SOURCE_LIBRARIES += rhl
COMPONENT_SOURCE_LIBRARIES += mediastreamer
COMPONENT_SOURCE_LIBRARIES += xtv_version
COMPONENT_SOURCE_LIBRARIES += xdat

ifeq ($(LLT_CLIENT), MS_CUNIT)
COMPONENT_SOURCE_LIBRARIES += tools_cunit
COMPONENT_SOURCE_LIBRARIES += ms_test_mor
endif

else

COMPONENT_SOURCE_LIBRARIES += deviceman
ifneq ($(FEATURE_NEXUS_PVR), used)
COMPONENT_SOURCE_LIBRARIES += mdi
endif
COMPONENT_SOURCE_LIBRARIES += rcm
COMPONENT_SOURCE_LIBRARIES += rhl
COMPONENT_SOURCE_LIBRARIES += xclient
COMPONENT_SOURCE_LIBRARIES += xcatalog
COMPONENT_SOURCE_LIBRARIES += xdb
COMPONENT_SOURCE_LIBRARIES += xdat
COMPONENT_SOURCE_LIBRARIES += xinit$(PDL_TYPE)$(XRPC)$(PROXY)
COMPONENT_SOURCE_LIBRARIES += xpsched
COMPONENT_SOURCE_LIBRARIES += xpush
COMPONENT_SOURCE_LIBRARIES += xpvr
COMPONENT_SOURCE_LIBRARIES += xsetup
COMPONENT_SOURCE_LIBRARIES += xtv_version
COMPONENT_SOURCE_LIBRARIES += xtvfs
COMPONENT_SOURCE_LIBRARIES += xutils
COMPONENT_SOURCE_LIBRARIES += xutils_high

ifeq ($(COMPONENTS_FOR_GSA), on)
COMPONENT_SOURCE_LIBRARIES += pcdb
endif

ifeq ($(XDIAG), on)
COMPONENT_SOURCE_LIBRARIES += xdiag
endif

ifeq ($(XTAG),on)
COMPONENT_SOURCE_LIBRARIES += xtag
endif

ifeq ($(SAM), on)
COMPONENT_SOURCE_LIBRARIES += sam
ifneq ($(FEATURE_NEXUS_PVR), used)
COMPONENT_SOURCE_LIBRARIES += ara
endif
endif

ifeq ($(XRPC), _xrpc)
COMPONENT_SOURCE_LIBRARIES+=xrpc_$(TestTools)_$(PROJ_NAME)
COMPONENT_SOURCE_LIBRARIES+=xremote_msg
endif
endif
#*********************************************************
# Include paths for this component
#*********************************************************
COMPONENT_INCLUDE_PATHS:=
# Fix for MSCQ1133761
export COMPONENT_CC_DEFINES

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************
include $(NDS_ROOT)/library.mk

###################
# End of Makefile #
###################
