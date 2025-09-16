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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################
ifneq (,$(findstring DISABLE_XMALLOC_DYNAMIC_LINKING,$(PROJECT_DEFINES)))
COMPONENT_C_FILES := xmalloc.c xstring.c fsm.c const.c tmpdebug.c alarm.c tdate.c
else
COMPONENT_C_FILES := cisco_malloc.c xstring.c fsm.c const.c tmpdebug.c alarm.c tdate.c
endif
## b64_enc_dec.c is not used from xutils module as it is already defined on another module notification services for android platforms
ifeq (,$(findstring XTVSER_ENABLE_ANDROID_PLATFORM,$(PROJECT_DEFINES)))
COMPONENT_C_FILES += b64_enc_dec.c
endif
COMPONENT_C_FILES += bidirect_list.c type2str.c 
COMPONENT_C_FILES += xutils_low.c xutils_staticlist.c ClientTrace.c xwchar.c



###################
# End of Makefile #
###################
