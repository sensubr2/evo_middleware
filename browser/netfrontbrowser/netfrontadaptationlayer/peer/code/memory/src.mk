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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################


COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/memory/nfmem.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/memory/nfaltmem.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/memory/nfaltcrisis.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/memory/nftankmem.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/memory/nfmemtracer.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/memory/nfaltpixmap.c

include $(SOURCE_LOCATION)/netfrontadaptationlayer/peer/code/memory/dlm/src.mk

###################
# End of Makefile #
###################
