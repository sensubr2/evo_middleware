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
#  Author       :  Tim J Maltby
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
##############################################################################

COMPONENT_C_FILES+=apioig.c
COMPONENT_C_FILES+=oqtpc.c
COMPONENT_C_FILES+=oqtpclnt.c
COMPONENT_C_FILES+=oqtpport.c
COMPONENT_C_FILES+=oqtptask.c
ifeq ($(findstring ENABLE_OOB_SUPPORT,$(COMPONENT_CC_DEFINES)),ENABLE_OOB_SUPPORT)
COMPONENT_C_FILES+=oob.c
COMPONENT_C_FILES+=oig.c
endif
COMPONENT_C_FILES+=oig_content_list.c

###################
# End of Makefile #
###################
