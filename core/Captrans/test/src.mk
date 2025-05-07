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
#  Description  :  Script to define C source files for compiling media_services
#                  CAPTRANS component test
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

COMPONENT_C_FILES += mock/captrans_mock_main.c
COMPONENT_C_FILES += ut/captrans_test_init.c
COMPONENT_C_FILES += ut/captrans_test_suites.c
COMPONENT_C_FILES += ut/captrans_test_control.c
COMPONENT_C_FILES += ut/captrans_test_mocks.c
COMPONENT_C_FILES += ut/captrans_test_test_utils.c
COMPONENT_C_FILES += mock/captrans_mock_cmcf.c
COMPONENT_C_FILES += mock/captrans_mock_api.c
COMPONENT_C_FILES += mock/captrans_mock_cisco_safec.c
COMPONENT_C_FILES += mock/captrans_mock_servmon.c
COMPONENT_C_FILES += mock/captrans_mock_mediastreamer.c
COMPONENT_C_FILES += mock/captrans_mock_sam.c
COMPONENT_C_FILES += mock/captrans_mock_storage_mngmt.c
COMPONENT_C_FILES += mock/captrans_mock_httpserver.c
COMPONENT_C_FILES += libpng/png.c
COMPONENT_C_FILES += libpng/pngerror.c
COMPONENT_C_FILES += libpng/pnggccrd.c
COMPONENT_C_FILES += libpng/pngget.c
COMPONENT_C_FILES += libpng/pngmem.c
COMPONENT_C_FILES += libpng/pngpread.c
COMPONENT_C_FILES += libpng/pngread.c
COMPONENT_C_FILES += libpng/pngrio.c
COMPONENT_C_FILES += libpng/pngrutil.c
COMPONENT_C_FILES += libpng/pngwrite.c
COMPONENT_C_FILES += libpng/pngrtran.c
COMPONENT_C_FILES += libpng/pngset.c
COMPONENT_C_FILES += libpng/pngtrans.c
COMPONENT_C_FILES += libpng/pngvcrd.c
COMPONENT_C_FILES += libpng/pngwio.c
COMPONENT_C_FILES += libpng/pngwtran.c
COMPONENT_C_FILES += libpng/pngwutil.c
COMPONENT_C_FILES += ut/captrans_test.c
COMPONENT_C_FILES += ut/captrans_test_http.c
COMPONENT_C_FILES += ut/captrans_test_input.c
COMPONENT_C_FILES += ut/captrans_test_output.c
COMPONENT_C_FILES += ut/captrans_test_decode_dvb.c
COMPONENT_C_FILES += ut/captrans_test_encode_ttml.c
COMPONENT_C_FILES += ut/captrans_test_utils.c
COMPONENT_C_FILES += ut/captrans_test_end2end.c
COMPONENT_C_FILES += ut/captrans_test_test_utils.c

###################
# End of Makefile #
###################

