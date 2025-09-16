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
COMPONENT_C_FILES += ../../plugins_repository/mor_flavor/src/conflict_policy.c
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

ifeq ($(XTVSER_FEATURE), PDL)
COMPONENT_C_FILES += ../../plugins_repository/generic/src/cdl_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/cdl_job.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/ip_resource_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/ip_resource_instance.c
endif

ifneq (,$(filter $(PROJECT_DEFINES),XTVSER_FEATURE_STREAMING_SUPPORT))
COMPONENT_C_FILES += ../../plugins_repository/generic/src/cont_str_job.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/cont_str_factory.c
endif

ifneq (,$(filter $(PROJECT_DEFINES),XTVSER_FEATURE_SIDELOADING_SUPPORT))
COMPONENT_C_FILES += ../../plugins_repository/generic/src/transcode_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/transcode_job.c
#endif
endif

ifneq (,$(filter $(PROJECT_DEFINES),XTVSER_FEATURE_SIDELOADING_SUPPORT XTVSER_FEATURE_STREAMING_SUPPORT))
COMPONENT_C_FILES += ../../plugins_repository/generic/src/decoder_imm_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/decoder_resource_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/decoder_resource_instance.c
COMPONENT_C_FILES += ../../plugins_repository/sky_flavor/src/decoder_imm_conf.c 
endif



COMPONENT_C_FILES += ./src/assignment_policy.c
COMPONENT_C_FILES += ./src/configurator.c
COMPONENT_C_FILES += ./stubs/project_stubs.c

COMPONENT_C_FILES += ../../plugins_repository/generic/src/ria.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/streaming_job_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/ric_factory.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/streaming_job.c
COMPONENT_C_FILES += ../../plugins_repository/generic/src/ric.c


ifneq (,$(findstring XTVSER_CONFIG_USE_CONTEXT_LOCATOR ,$(PROJECT_DEFINES))) 
COMPONENT_C_FILES += ./src/rcm_if_pip.c
else
COMPONENT_C_FILES += ./src/rcm_if_generic.c
endif
###################
# End of Makefile #
###################
