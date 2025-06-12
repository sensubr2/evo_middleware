#
# Copyright (c) NDS Limited 2005
# 
# P R O P R I E T A R Y & C O N F I D E N T I A L
# 
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# NDS Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with NDS Limited.
# Use of this material without an express licence from NDS Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.
#

###############################
# Infrastructure & middleware
###############################

###############################
# Test Tools
###############################
#LIBRARIES_MAKEDIR_tools_cunit := tests/CUnit-2.0-2
#LIBRARIES_OUTDIR_tools_cunit := tests/CUnit-2.0-2

### Diagnostics ###
LIBRARIES_DIR_diag_log := system_libraries/diag/src/log/src
# LIBRARIES_MAKEDIR_diag_log := system_libraries/diag/src/log/src
# LIBRARIES_OUTDIR_diag_log := system_libraries/diag

### MemMan ###
LIBRARIES_DIR_memman := system_libraries/memman/src
# LIBRARIES_MAKEDIR_memman := system_libraries/memman/src
# LIBRARIES_OUTDIR_memman := system_libraries/memman

### System string ###
LIBRARIES_DIR_systemstring:= system_libraries/systemstring/src
LIBRARIES_OUTDIR_systemstring:= system_libraries/systemstring 

### System object ###
LIBRARIES_DIR_systemobject:= system_libraries/systemobject/src
LIBRARIES_OUTDIR_systemobject:= system_libraries/systemobject

LIBRARIES_MAKEDIR_sr_pdm_mock := system_resource_management/pdm/mock
LIBRARIES_OUTDIR_sr_pdm_mock := system_resource_management/pdm
 
###############################
# AVCU
###############################

### Client library ###
LIBRARIES_DIR_avcu_server := misc_libraries/avcu/src/server
LIBRARIES_DIR_avcu_client := misc_libraries/avcu/src/client
# LIBRARIES_MAKEDIR_avcu := misc_libraries/avcu/src
# LIBRARIES_OUTDIR_avcu := misc_libraries/avcu


### AVCU test ###
LIBRARIES_DIR_avcu_test := misc_libraries/avcu/test
# LIBRARIES_MAKEDIR_avcu_test := misc_libraries/avcu/test
# LIBRARIES_OUTDIR_avcu_test := misc_libraries/avcu/test
 

### AVCU cunit test ###
LIBRARIES_DIR_avcu_cunit := misc_libraries/avcu/test/cunit/avcu_process
LIBRARIES_DIR_avcu_client_cunit := misc_libraries/avcu/test/cunit/client_process
LIBRARIES_DIR_avcu_server_cunit := misc_libraries/avcu/test/cunit/mw_process
 
 
