#############################################################################
#  Copyright (c) 2008  : NDS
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/clientcwrapper.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/psetup.c 

ifeq ($(BOX_TYPE), zapper)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/conflictcwrapper.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/metadatastubs.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/pscmain.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/pvrcwrapper.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/rasp_stubs.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/signupcwrapper.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/utilsetupcwrapper.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/suppresscwrapper.cpp 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/ffsimp.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/sml_stubs.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/md_stubs.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/xi64.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/xi64s.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/xsegstubs.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/xtvfsstubs.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/devmancwrapper.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/pclientwrapper.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/pcatalogwrapper.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/prcmwrapper.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)psclitecwrapper/src/pstubs.c
endif

###################
# End of Makefile #
###################
