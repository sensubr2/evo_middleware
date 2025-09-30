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
#  Author       :  Saravanan KR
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



include $(SOURCE_LOCATION)/qtbrowser/code/glue/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/launcher/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/media/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/memory/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/file/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/bridge/src.mk
COMPONENT_C_FILES+=qtbrowser/code/wkenginit.c
COMPONENT_C_FILES+=qtbrowser/code/wkevent.c
COMPONENT_C_FILES+=qtbrowser/code/wkmutex.c
COMPONENT_C_FILES+=qtbrowser/code/wkstrutil.c
COMPONENT_C_FILES+=qtbrowser/code/wkdebug.c

###################
# End of Makefile #
###################
