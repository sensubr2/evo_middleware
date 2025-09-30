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
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caerr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/camsg.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caapi.c
ifeq ($(strip $(MHDK_STBS)), used)
  COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/mhdkcaapi.c
else
  COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caemailapi.c
endif  
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/cachain.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caciapi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caconfig.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caemail.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caoshndl.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/cappvacc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/cappvapi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/cappvevd.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/cappvevh.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/cappvopt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/caprice.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/catable.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/causer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/cautil.c

ifeq ($(FEATURE_ENABLE_QR_CODE_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/qr_code.c
endif

ifeq ($(FEATURE_HE_PURCHASE_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/capurchaseapi.c
endif

ifeq ($(FEATURE_PROXIMITY_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/capxm.c
endif

ifeq ($(FEATURE_COVERT_FP_EX), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/covertfpapp.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)app/code/covertfpapptest.c
endif

##FOR_PCLINT=caerr.c
##FOR_PCLINT=camsg.c
##FOR_PCLINT=caapi.c
##FOR_PCLINT=cachain.c
##FOR_PCLINT=caciapi.c
##FOR_PCLINT=caconfig.
##FOR_PCLINT=caemail.c
##FOR_PCLINT=caoshndl.c
##FOR_PCLINT=cappvacc.c
##FOR_PCLINT=cappvapi.c
##FOR_PCLINT=cappvevd.c
##FOR_PCLINT=cappvevh.c
##FOR_PCLINT=cappvopt.c
##FOR_PCLINT=caprice.c
##FOR_PCLINT=catable.c
##FOR_PCLINT=causer.c
##FOR_PCLINT=cautil.c

###################
# End of Makefile #
###################
