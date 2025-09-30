#############################################################################
#  Copyright (c) 2010  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################

# Actual UMS stuff
LIBRARIES_DIR_ums := common_middleware/ums/src
LIBRARIES_OUTDIR_ums := common_middleware/ums

# UMS system dependencies
LIBRARIES_DIR_diag_log := system_libraries/diag/src/log/src
LIBRARIES_OUTDIR_diag_log := system_libraries/diag
LIBRARIES_DIR_memman := system_libraries/memman/src
LIBRARIES_OUTDIR_memman := system_libraries/memman
LIBRARIES_DIR_systemitc := system_libraries/systemitc/src
LIBRARIES_OUTDIR_systemitc := system_libraries/systemitc
LIBRARIES_DIR_systemutil := system_libraries/systemutil/src
LIBRARIES_OUTDIR_systemutil := system_libraries/systemutil
LIBRARIES_DIR_systemconfig := system_libraries/systemconfig/src
LIBRARIES_OUTDIR_systemconfig := system_libraries/systemconfig
LIBRARIES_DIR_systemalarm := system_libraries/systemalarm/src
LIBRARIES_OUTDIR_systemalarm := system_libraries/systemalarm
LIBRARIES_DIR_systemtime := system_libraries/systemtime/src
LIBRARIES_OUTDIR_systemtime := system_libraries/systemtime
LIBRARIES_DIR_systemlocator := system_libraries/systemlocator/src
LIBRARIES_OUTDIR_systemlocator := system_libraries/systemlocator
LIBRARIES_DIR_systemstring := system_libraries/systemstring/src
LIBRARIES_OUTDIR_systemstring := system_libraries/systemstring

# Required for testing
LIBRARIES_DIR_ums_test_mod:=common_middleware/ums/test/module
LIBRARIES_OUTDIR_ums_test_mod:=common_middleware/ums/test/module
LIBRARIES_DIR_ums_test_cmp:=common_middleware/ums/test/component
LIBRARIES_OUTDIR_ums_test_cmp:=common_middleware/ums/test/component

LIBRARIES_DIR_MEMWATCH := common_middleware/ums/test/memwatch
LIBRARIES_OUTDIR_MEMWATCH := common_middleware/ums/test/memwatch

LIBRARIES_DIR_mock_ixml := common_middleware/ums/test/ixml
LIBRARIES_OUTDIR_mock_ixml := common_middleware/ums/test/ixml

LIBRARIES_DIR_tools_cunit := tests/CUnit-2.0-2
LIBRARIES_OUTDIR_tools_cunit := tests/CUnit-2.0-2
LIBRARIES_DIR_tools_expat := tests/expat-2.0.0
LIBRARIES_OUTDIR_tools_expat := tests/expat-2.0.0
LIBRARIES_DIR_tools_scew := tests/scew-0.4.0
LIBRARIES_OUTDIR_tools_scew := tests/scew-0.4.0

# Dependencies of components being used
LIBRARIES_DIR_systemlang := system_libraries/systemlang/src
LIBRARIES_OUTDIR_systemlang := system_libraries/systemlang
