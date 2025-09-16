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

ifeq ($(findstring XTVSER_FEATURE_USE_TMPFS, $(PROJECT_DEFINES)), )
    COMPONENT_C_FILES :=	xdevman_task.c
    COMPONENT_C_FILES +=	xdev_discovery.c
    COMPONENT_C_FILES +=	xdev_factory.c
    COMPONENT_C_FILES +=	xdev_PD_mass_storage.c
    COMPONENT_C_FILES +=	xdev_physical_device.c
    COMPONENT_C_FILES +=	xdev_LD_exp_disk.c
    COMPONENT_C_FILES +=	xdev_logical_device.c
    COMPONENT_C_FILES +=	xdev_manager.c
    COMPONENT_C_FILES +=	xdevman_wrapper.c

    #ifdef XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER
    ifneq (,$(findstring XTVSER_FEATURE_DISABLE_OLD_DEVICE_MANAGER,$(PROJECT_DEFINES)))
        COMPONENT_C_FILES +=	deviceman_wrapper.c
    else
        COMPONENT_C_FILES +=	deviceman.c
        COMPONENT_C_FILES +=	deviceman_task.c
    endif
else
    COMPONENT_C_FILES :=	xdevman_task.c
    COMPONENT_C_FILES +=	deviceman_tmpfs.c
endif
###################
# End of Makefile #
###################
