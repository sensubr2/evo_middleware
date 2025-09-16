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

COMPONENT_C_FILES :=
COMPONENT_C_FILES += ../../plugins_repository/iq2_flavor/src/conflict_policy.c
COMPONENT_C_FILES += ../../plugins_repository/sky_flavor/src/disk_book_conf.c
COMPONENT_C_FILES += ../../plugins_repository/sky_flavor/src/disk_imm_conf.c
COMPONENT_C_FILES += ../../plugins_repository/sky_flavor/src/disk_save_conf.c
COMPONENT_C_FILES += ../../plugins_repository/sky_flavor/src/tuner_book_conf.c
COMPONENT_C_FILES += ../../plugins_repository/sky_flavor/src/tuner_imm_conf.c
COMPONENT_C_FILES += ../../plugins_repository/sky_flavor/src/reminder_book_conf.c 
COMPONENT_C_FILES += ../../plugins_repository/generic/src/disk_book_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/disk_imm_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/disk_save_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/tuner_book_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/tuner_imm_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/reminder_book_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/fast_forward.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/resolve_instructions.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/job_resources_private.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/live_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/live_job.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/recording_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/recording_job.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/rb_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/rb_job.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/disk_resource_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/disk_resource_instance.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/tuner_resource_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/tuner_resource_instance.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/proj_obc_views.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/rcm_proj_funcs.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/da_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/da_job.c
COMPONENT_C_FILES += ./src/assignment_policy.c
COMPONENT_C_FILES += ./src/configurator.c
COMPONENT_C_FILES += ./stubs/project_stubs.c

ifeq ($(XTVSER_FEATURE), PDL)
COMPONENT_C_FILES += ../../plugins_repository/generic/src/cdl_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/cdl_job.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/ip_resource_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/ip_resource_instance.c
endif




###################
# End of Makefile #
###################
