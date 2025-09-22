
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
######HARM_PLATFORM_DEFINES+= _SSIZE_T
HARM_PLATFORM_DEFINES+= HARM_VxWrks
HARM_PLATFORM_DEFINES+= VXWORKS
HARM_PLATFORM_DEFINES+= DVB_PLATFORM
HARM_PLATFORM_DEFINES+= USE_MDI_XTV6
HARM_PLATFORM_DEFINES+= NEW_METADATA
HARM_PLATFORM_DEFINES+= XH_RHI_COMMON_RASP_EVENT
HARM_PLATFORM_DEFINES+= NO_MDI_POWER_RECOVERY_SUPPORT
HARM_PLATFORM_DEFINES+= XDEBUG_STANDALONE
HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_PROJECT_SKYIT_PLUS
HARM_PLATFORM_DEFINES+= XH_RHI_INCLUDE_LAST_EVENT_NOTIFY
HARM_PLATFORM_DEFINES+= XTVSER_CONFIG_MW_OPENTV # Those defines were taken from xtvser_common.h (after separation)
HARM_PLATFORM_DEFINES+= SUPPORT_ATA_RAW_COMMAND
HARM_PLATFORM_DEFINES+= INCLUDE_GET_POSITION_API
#HARM_PLATFORM_DEFINES+= XTV_HARM_RECORD_WAIT_CW_ENABLE 

HARM_INCLUDE_PATHS:=$(NDS_ROOT)/$(NDS_PLATFORM_TREE)/opentv/include
HARM_INCLUDE_PATHS+= $(NDS_ROOT)/$(NDS_PLATFORM_TREE)/nds/xtvser/xtvfs/export

HARM_MAKE_ARGS:=
HARM_MAKE_ARGS+=MIDDLEWARE=otv
HARM_MAKE_ARGS+=INCLUDE_OPENTV=TRUE
HARM_MAKE_ARGS+=MPEG4=YES
