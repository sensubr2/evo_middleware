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
#  Description  :  Script to define C & CPP source files for compiling smp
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
#  COMPONENT_C_FILES    Exported list of ".c" & ".cpp" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

LOCAL_MSG:= "************In  RF4CEAPP_files *************"
    $(call WARNING, LOCAL_MSG)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/remote_params.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/rf4ce_device_instance.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/rf4ceapp_if.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)mwprocessinterface/rf4ce_mw_proxy.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)swupgrade/SWupgradeService_Adaptor.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)swupgrade/SWUpgradeParams.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)swupgrade/SWUpgradeFileParams.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)swupgrade/SWUpgradeSession.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/rf4ceapp_utils.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/rf4ceapp_port.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/rf4ceapp_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)common/rf4ce_event.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)UAPI/wrapper/uapi_wrapper.c

ifeq ($(FEATURE_REMOTE_QUICKSET), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/qs_mgr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/qs_debug.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/quickset.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/qs_if.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/qs_session.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/qs_thread.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/adaptor/qs_adaptor.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/qs_notify.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/qs_ir.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)quickset/src/rapi_wrapper.c
endif
$(warning ============ DBGANTO2 $(SOURCE_OFFSET) $(LIBRARIES_INCDIR_mw_process) $(COMPONENT_C_FILES)=============)
###################
# End of Makefile #
###################
