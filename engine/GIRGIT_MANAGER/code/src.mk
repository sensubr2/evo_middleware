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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/gim_version.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/girgitmanager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/gimloggerutil.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/updatemanager/updatemanager.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/updatemanager/skinscheduler.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/updatemanager/urlretriever.c


COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/triggerhandler/emmtrigger.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/triggerhandler/urltrigger.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/triggerhandler/triggerhandler.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/loader/loaderfactory.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/loader/skinloader.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/loader/skincatalogloader.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/parser/girgitconfig.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/parser/girgitcontrol.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/parser/girgitparser.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/persistencecontroller/persistencecontroller.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)code/util/gimutil.c



###################
# End of Makefile #
###################

