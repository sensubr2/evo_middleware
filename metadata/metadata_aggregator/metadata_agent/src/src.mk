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

-include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk

COMPONENT_C_FILES := aggregator_upnp_browsesession_helper.c
COMPONENT_C_FILES += aggregator_upnp_searchsession_helper.c
COMPONENT_C_FILES += aggregator_context_helper.c
COMPONENT_C_FILES += aggregator_device_mgr.c
COMPONENT_C_FILES += aggregator_log_print.c
COMPONENT_C_FILES += aggregator_memory_helper.c
COMPONENT_C_FILES += aggregator_pbag_helper.c
COMPONENT_C_FILES += aggregator_system_config_helper.c
COMPONENT_C_FILES += aggregator_upnp_device_mgr.c
COMPONENT_C_FILES += aggregator_util.c
COMPONENT_C_FILES += aggregator_upnp_devicebrowselist.c
COMPONENT_C_FILES += aggregator_property_mapper.c
COMPONENT_C_FILES += aggregator_pcdb.c
COMPONENT_C_FILES += aggregator_task.c
COMPONENT_C_FILES += aggregator_pcdb_data_util.c
COMPONENT_C_FILES += aggregator_pcdb_device.c
COMPONENT_C_FILES += aggregator_system_module_helper.c
COMPONENT_C_FILES += aggregator_upnp_data_util.c
COMPONENT_C_FILES += aggregator_debug.c
COMPONENT_C_FILES += aggregator_pcdb_wrap.c
COMPONENT_C_FILES += aggregator_init.c
COMPONENT_C_FILES += magif.c
COMPONENT_C_FILES += aggregator_device_cache.c

###################
# End of Makefile #
###################
