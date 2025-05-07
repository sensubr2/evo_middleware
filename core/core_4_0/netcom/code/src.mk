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
#  Description  :  Script to define C source files for compiling network communication module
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


COMPONENT_C_FILES+=DnsMediator.c
COMPONENT_C_FILES+=secsock.c
COMPONENT_C_FILES+=SecureSocket.c
COMPONENT_C_FILES+=socket_selection.c

ifeq ($(DRIVERS_API),cdi)
COMPONENT_C_FILES+=IPV4Socket.c
COMPONENT_C_FILES+=LinuxSocketGrpObject.c
endif

COMPONENT_C_FILES+=TreckSocket.c
COMPONENT_C_FILES+=TreckSocketGrpObject.c

ifeq ($(FEATURE_IPV6_SUPPORT),used)
COMPONENT_C_FILES+=IPV6Socket.c
COMPONENT_C_FILES+=V6DnsResolution.c
else
COMPONENT_C_FILES+=TreckDnsResolution.c
endif

###################
# End of Makefile #
###################
