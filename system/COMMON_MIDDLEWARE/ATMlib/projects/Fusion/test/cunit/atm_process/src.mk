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

COMPONENT_C_FILES := src/atm_main_cunit.c
COMPONENT_C_FILES += src/atm_test_common.c
COMPONENT_C_FILES += src/atm_test_itc.c
COMPONENT_C_FILES += src/atm_test_run_level.c
COMPONENT_C_FILES += src/atm_test_dpe.c
COMPONENT_C_FILES += src/atm_test_dpe_launch1.c
COMPONENT_C_FILES += src/atm_test_dpg_launch1.c
COMPONENT_C_FILES += src/atm_test_campman.c
COMPONENT_C_FILES += src/atm_test_carman.c
COMPONENT_C_FILES += src/atm_test_dpg.c
COMPONENT_C_FILES += src/atm_test_api.c
COMPONENT_C_FILES += src/atm_test_other_comps.c

#ATM MPL CAT tests
COMPONENT_C_FILES += src/atm_mpl_cat/src/atm_test_mpl_cat.c
COMPONENT_C_FILES += src/atm_mpl_cat/src/atm_test_mpl_cat_insert.c
COMPONENT_C_FILES += src/atm_mpl_cat/src/atm_test_mpl_cat_ads_select.c
COMPONENT_C_FILES += src/atm_mpl_cat/src/atm_test_mpl_cat_cmp_select.c
COMPONENT_C_FILES += src/atm_mpl_cat/src/atm_test_mpl_cat_join_select.c
COMPONENT_C_FILES += src/atm_mpl_cat/src/atm_test_mpl_cat_crd_select.c
COMPONENT_C_FILES += src/atm_mpl_cat/src/atm_test_mpl_cat_consistency.c

#ATM MPL PS tests
COMPONENT_C_FILES += src/atm_mpl_ps/src/atm_test_mpl_ps.c

#ATM MPL DISKMAN tests
COMPONENT_C_FILES += src/atm_mpl_diskman/src/atm_test_mpl_diskman.c

#ATM MPL PM tests
COMPONENT_C_FILES += src/atm_mpl_pm/src/atm_test_pm.c

#ATM MPL Blacklist tests
COMPONENT_C_FILES += src/atm_mpl_blacklist/src/atm_test_blacklist.c

#ATM MPL CONTENT tests
COMPONENT_C_FILES += src/atm_mpl_content/src/atm_test_mpl_content_sbm.c
COMPONENT_C_FILES += src/atm_mpl_content/src/atm_test_mpl_content_pcat.c
COMPONENT_C_FILES += src/atm_mpl_content/src/atm_test_mpl_content.c

#ATM Performance tests
COMPONENT_C_FILES += src/atm_performance/src/atm_performance_utils.c
COMPONENT_C_FILES += src/atm_performance/src/atm_performance.c

#Test Utils
COMPONENT_C_FILES += src/atm_test_utils/atm_test_input_ca_data.c
COMPONENT_C_FILES += src/atm_test_utils/atm_test_input_pam.c
COMPONENT_C_FILES += src/atm_test_utils/atm_test_input_tpm.c
COMPONENT_C_FILES += src/atm_test_utils/atm_test_input_manifest.c
COMPONENT_C_FILES += src/atm_test_utils/atm_test_input_promo.c
COMPONENT_C_FILES += src/atm_test_utils/atm_test_input_pcat.c
COMPONENT_C_FILES += src/atm_test_utils/atm_test_utils.c

#Stubs
COMPONENT_C_FILES += stubs/sysinit_stub.c
COMPONENT_C_FILES += stubs/mhc_stub.c
COMPONENT_C_FILES += stubs/prefs_stub.c
COMPONENT_C_FILES += stubs/vgc_api_stub.c
COMPONENT_C_FILES += stubs/pdm_fs_stub.c
COMPONENT_C_FILES += stubs/sbm_stub.c
COMPONENT_C_FILES += stubs/uam_api_stub.c
COMPONENT_C_FILES += stubs/rnc_stub.c
COMPONENT_C_FILES += stubs/vgc_ntf_stub.c

#Hooks
ifeq ($(ATM_TEST_ENV),YES) 
COMPONENT_C_FILES += hooks/src/atmlib_mpl_content_hooks.c
endif

###################
# End of Makefile #
###################
