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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/gimunittest.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/binaryparser/binaryparser_testcase.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/binaryparser/binaryparser_testcase1.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/binaryparser/binaryparser_testcase2.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/binaryparser/binaryparser_testcase3.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/binaryparser/binaryparser_testcase4.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/binaryparser/binaryparser_testcase5.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT1.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT2.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT3.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT4.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT5.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT6.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT7.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT8.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT9.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT10.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT11.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT12.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT13.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT14.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT15.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT16.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT17.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT18.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/loaderfactory/loaderfactoryUT19.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/persistencetheme/persistencetheme_testcase.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/persistencetheme/persistencetheme_testcase1.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/persistencetheme/persistencetheme_testcase2.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/persistencetheme/persistencetheme_testcase3.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/persistencetheme/persistencetheme_testcase4.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/persistencetheme/persistencetheme_testcase5.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/persistencetheme/persistencetheme_testcase6.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase1.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase2.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase3.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase4.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase5.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase6.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase7.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase8.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase9.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase10.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase11.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase12.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase13.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase14.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/skinscheduler/skinscheduler_testcase15.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/themecatalog/themecatalog_testcase.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/themecatalog/themecatalog_testcase1.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT1.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT2.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT3.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT4.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT5.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT6.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT7.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT8.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT9.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT10.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT11.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT12.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT13.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT14.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT15.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT16.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT17.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT18.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT19.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT20.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/triggerhandler/triggerhandlerUT21.c

#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase1.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase2.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase3.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase4.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase5.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase6.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase7.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase8.c
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)unittest/updatemanager/updatemanager_testcase9.c

###################
# End of Makefile #
###################

