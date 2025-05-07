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

#BY DEFAULT CRID RESOLVER SRC IS COMMENTED
ENABLE_CRID_RESOLVER_SRC:=unused

#ENABLE CRID RESOLVER SRC ONLY WHEN SERIES LINK OR XPUSH IS ENABLED
ifeq ($(FEATURE_SERIES_LINK),used)
ENABLE_CRID_RESOLVER_SRC:=used
else
ifeq ($(FEATURE_XPUSH),used)
ENABLE_CRID_RESOLVER_SRC:=used
endif
endif

COMPONENT_C_FILES:=cahdiver.c
ifneq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=sems.c
else
ifeq ($(FEATURE_IBSI_SUPPORT),used)
COMPONENT_C_FILES+=sems.c
endif
endif
COMPONENT_C_FILES+=tv_core.c
#COMPONENT_C_FILES+=xt_trig.c
COMPONENT_C_FILES+=xtimer.c
COMPONENT_C_FILES+=crtimes.c

#ADD XTV SUPPORT STUB FILE ONLY WHEN XTV OR CRID RESOLVER NOT ENABLED
ifeq ($(FEATURE_PVR_SUPPORT),unused)
COMPONENT_C_FILES+=xsptstub.c
else
ifeq ($(ENABLE_CRID_RESOLVER_SRC),unused)
COMPONENT_C_FILES+=xsptstub.c
endif
endif


######################
# XTV SUPPORT SOURCE #
######################
ifeq ($(FEATURE_PVR_SUPPORT),unused)
#DO NOTHING
else
COMPONENT_C_FILES+=plbfile.c
COMPONENT_C_FILES+=plbpsc.c
COMPONENT_C_FILES+=plbsvm.c
COMPONENT_C_FILES+=plbtask.c
COMPONENT_C_FILES+=recmain.c
COMPONENT_C_FILES+=recpsc.c
COMPONENT_C_FILES+=recsvm.c
COMPONENT_C_FILES+=rectask.c
COMPONENT_C_FILES+=trgmain.c
COMPONENT_C_FILES+=trgpsc.c
COMPONENT_C_FILES+=trgsvm.c
COMPONENT_C_FILES+=trgtask.c
#COMPONENT_C_FILES+=plbapp.c
endif

########################
# CRID RESOLVER SOURCE #
########################
ifeq ($(ENABLE_CRID_RESOLVER_SRC),used)
COMPONENT_C_FILES+=cridsrs.c
COMPONENT_C_FILES+=crimain.c
COMPONENT_C_FILES+=critask.c
COMPONENT_C_FILES+=crmatch.c
COMPONENT_C_FILES+=crparser.c
ifeq ($(FEATURE_MHSI_SUPPORT),used)
COMPONENT_C_FILES+=crsmain_mhsi.c
COMPONENT_C_FILES+=crstask_mhsi.c
else
COMPONENT_C_FILES+=crsmain.c
COMPONENT_C_FILES+=crstask.c
endif
COMPONENT_C_FILES+=xt_t310.c

#COMPONENT_C_FILES+=crfmain.c
#COMPONENT_C_FILES+=crftask.c
#COMPONENT_C_FILES+=xt_t280.c

endif

ifeq ($(LINEAR_DAI_DELIVERY_SYSTEM), bdl)
ifeq ($(FEATURE_DAI_OPTIMISED_BDL), used)
ENABLE_CRID_RESOLVER_SRC:=used
endif
COMPONENT_C_FILES+=saevtb_booking.c
endif

ifeq ($(FEATURE_USB_CAM),used)
COMPONENT_C_FILES+=usbcamtask.c
endif

ifeq ($(DEBUG_LOG_IEX_LOGGER), used)
include $(COMPONENTS_DIR)/$(LIBRARIES_MAKEDIR_core_4_0)/xtvsupt/test/src.mk
endif

###################
# End of Makefile #
###################
