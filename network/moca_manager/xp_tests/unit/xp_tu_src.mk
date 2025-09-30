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
#  File Name    :  xp_tu_src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling xp tests for
#                  data provider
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

# Component source files
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_api.c 
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_cfg.c
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_task.c
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_mgr.c
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_lib_interface.c
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_integrate.c
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_event_handler.c
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/src/test_moca_app_services.c
COMPONENT_C_FILES += ../../../moca_manager/xp_tests/unit/moca_lib_stubs.c

###################
# End of Makefile #
###################

