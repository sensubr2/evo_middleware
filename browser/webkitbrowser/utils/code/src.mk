#############################################################################
#  Copyright (c) 2013  : Cisco Systems
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Cisco Systems. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  src.mk
#  Version      :
#  Author       :  ArunPrasad R
#  Type of file :  makefile
#  Project      :
#  Description  :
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

COMPONENT_C_FILES+=utils/code/EvoUtils.cpp
COMPONENT_C_FILES+=utils/code/EvoMainThread.cpp

COMPONENT_MOC_FILES+=utils/include/EvoMainThread.h

###################
# End of Makefile #
###################
