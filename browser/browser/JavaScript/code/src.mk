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
#  Author       :  Umesh
#  Type of file :  makefile
#  Project      :  
#  Description  :  Script to define C source files for compiling jscript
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

COMPONENT_C_FILES:=
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsapi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsarena.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsarray.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsatom.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsbool.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jscntxt.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdate.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdbgapi.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdhash.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsdtoa.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsemit.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsexn.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsfile.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsfun.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsgc.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jshash.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsinterp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jslog2.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jslong.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsnum.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsobj.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsopcode.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsparse.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsprf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsregexp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsscan.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsscope.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsscript.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)jsstr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)prmjtime.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)smalloc.c

###################
# End of Makefile #
###################
