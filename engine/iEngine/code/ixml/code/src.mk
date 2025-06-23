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
#  Author       :  Vinod Kumar Mishra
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/attr.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/document.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/element.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/ixml.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/ixmlmembuf.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/ixmlparser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/namednodemap.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/node.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)ixml/code/nodelist.c

###################
# End of Makefile #
###################
