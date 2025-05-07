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
#  Description  :  Script to define C source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES:=httpctsk.c
COMPONENT_C_FILES+=httpresp.c
COMPONENT_C_FILES+=httpsm.c
ifneq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_C_FILES+=httpip.c
endif
COMPONENT_C_FILES+=httpofs.c

COMPONENT_C_FILES+=http_socket.c
COMPONENT_C_FILES+=http_dns.c
COMPONENT_C_FILES+=http_power_manager.c
COMPONENT_C_FILES+=process_data.c
COMPONENT_C_FILES+=ofs_communicator.c
COMPONENT_C_FILES+=http_sgw.c

COMPONENT_C_FILES+=net_loc.c
COMPONENT_C_FILES+=http_url.c
COMPONENT_C_FILES+=httphdr_stream.c
COMPONENT_C_FILES+=httphdr_cache.c
COMPONENT_C_FILES+=http_header.c
COMPONENT_C_FILES+=httprequest.c
COMPONENT_C_FILES+=http_diagnostics.c

COMPONENT_C_FILES+=httpresponseprocessor.c
COMPONENT_C_FILES+=httpsession.c

###################
# End of Makefile #
###################
