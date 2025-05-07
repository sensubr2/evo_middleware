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
#  Description  :  Script to define C source files for compiling smp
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
COMPONENT_C_FILES:=bitmpobj.c
COMPONENT_C_FILES+=checkbox.c
COMPONENT_C_FILES+=creatobj.c
COMPONENT_C_FILES+=draw.c
COMPONENT_C_FILES+=drawgo.c
COMPONENT_C_FILES+=drawimg.c
COMPONENT_C_FILES+=drbitmap.c
COMPONENT_C_FILES+=drscale.c
COMPONENT_C_FILES+=drtxtln.c
COMPONENT_C_FILES+=fing_bmp.c
COMPONENT_C_FILES+=genobj.c
COMPONENT_C_FILES+=guiheap.c
COMPONENT_C_FILES+=guipool.c
COMPONENT_C_FILES+=initgui.c
COMPONENT_C_FILES+=lgfntobj.c
COMPONENT_C_FILES+=lgtxtobj.c
COMPONENT_C_FILES+=listman.c
COMPONENT_C_FILES+=listobj.c
COMPONENT_C_FILES+=ndsbmpv1.c
COMPONENT_C_FILES+=osdobj.c
COMPONENT_C_FILES+=scale.c
COMPONENT_C_FILES+=strfobj.c
COMPONENT_C_FILES+=strnobj.c
COMPONENT_C_FILES+=textdraw.c
COMPONENT_C_FILES+=textobj.c

###################
# End of Makefile #
###################
