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

ifeq (used, $(strip $(ATM_MPL_CAT_STUB)))
COMPONENT_C_FILES := atm_mpl_cat_object_stub.c
COMPONENT_C_FILES += atm_mpl_cat_select_stub.c
COMPONENT_C_FILES += atm_mpl_cat_sspec_stub.c
COMPONENT_C_FILES += atm_mpl_cat_view_stub.c
COMPONENT_C_FILES +=  atm_mpl_cat_vlist_stub.c
COMPONENT_C_FILES += cdb_stub.c
else
COMPONENT_C_FILES := atm_mpl_cat_object.c atm_mpl_cat_select.c atm_mpl_cat_sspec.c atm_mpl_cat_view.c atm_mpl_cat_vlist.c
COMPONENT_C_FILES += cdb.c
endif
COMPONENT_C_FILES += cdb_utils.c
COMPONENT_C_FILES += tbl_db_ver.c tbl_ads.c tbl_cai.c tbl_camp.c tbl_instances.c tbl_crd.c
 
###################
# End of Makefile #
###################
