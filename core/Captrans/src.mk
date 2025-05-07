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
#                  CAPTRANS component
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
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/config/captrans_config.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/control/captrans_itc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/control/captrans_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/control/captrans_sysinit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/control/captrans_control.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/utils/captrans_utils.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/input/captrans_input.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/input/captrans_monitor.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/input/captrans_input_if.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/input/captrans_input_esdecode.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/output/captrans_output.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/decode/dvb/captrans_decode_dvb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/decode/teletext/captrans_decode_ttx.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/decode/closed_caption/captrans_decode_cc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/decode/closed_caption/captrans_decode_cc_708.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/decode/closed_caption/captrans_decode_cc_608.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/encode/webvtt/captrans_encode_webvtt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/encode/ttml/captrans_encode_ttml.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/http/captrans_http.c

###################
# End of Makefile #
###################
