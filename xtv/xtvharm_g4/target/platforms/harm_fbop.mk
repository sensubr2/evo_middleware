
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
#  File Name    :  harm_xxxx.mk
#  Type of file :  makefile
#  Description  :  Harmonizer platforms defines 
##############################################################################

HARM_PLATFORM_DEFINES:=
HARM_PLATFORM_DEFINES+= DVB_PLATFORM
HARM_PLATFORM_DEFINES+= HARM_VxWrks
HARM_PLATFORM_DEFINES+= VXWORKS
HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_OS_VXWORKS
HARM_PLATFORM_DEFINES+= _SSIZE_T
HARM_PLATFORM_DEFINES+= trace=XTV_Harm_trace
HARM_PLATFORM_DEFINES+= USE_MDI_XTV6
HARM_PLATFORM_DEFINES+= NEW_METADATA
HARM_PLATFORM_DEFINES+= XH_RHI_COMMON_RASP_EVENT
HARM_PLATFORM_DEFINES+= NO_MDI_POWER_RECOVERY_SUPPORT
HARM_PLATFORM_DEFINES+= XDEBUG_STANDALONE
#HARM_PLATFORM_DEFINES+= PRA
HARM_PLATFORM_DEFINES+= PDL
HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_PROJECT_SKY_PLUS
HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_XPUSH_ON
HARM_PLATFORM_DEFINES+= HARMONIZER_PDL
HARM_PLATFORM_DEFINES+= XDEBUG_STANDALONE_WITH_FS
HARM_PLATFORM_DEFINES+= OLD_XTVFS
HARM_PLATFORM_DEFINES+= USE_XDEBUG_LOG

# this define affects the new xdebug, should use this xdebug now
HARM_PLATFORM_DEFINES+= XDEBUG_CONFIG_REGISTER_STUBS_FOR_STANDALONE

##HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD
HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_MW_OPENTV # Those defines were taken from xtvser_common.h (after separation)
HARM_PLATFORM_DEFINES+= XH_RHI_INCLUDE_LAST_EVENT_NOTIFY
HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_PROJECT_FOXTEL

HARM_INCLUDE_PATHS:=$(NDS_ROOT)/$(NDS_PLATFORM_TREE)/opentv/include
HARM_INCLUDE_PATHS:=$(NDS_ROOT)/$(NDS_PLATFORM_TREE)/nds/xtvser/mdi/export
HARM_INCLUDE_PATHS:=$(NDS_ROOT)/$(NDS_PLATFORM_TREE)/nds/flm/inc
HARM_INCLUDE_PATHS:=$(NDS_ROOT)/$(NDS_PLATFORM_TREE)/nds/xtvser/inc
HARM_INCLUDE_PATHS:=$(NDS_ROOT)/$(NDS_PLATFORM_TREE)/nds/xtvser/mediastreamer/inc
# HARM_INCLUDE_PATHS:=$(NDS_ROOT)/$(NDS_PLATFORM_TREE)/opentv/include

HARM_MAKE_ARGS:=
HARM_MAKE_ARGS+=MIDDLEWARE=otv
HARM_MAKE_ARGS+=INCLUDE_OPENTV=TRUE
HARM_MAKE_ARGS+=MPEG4=YES
