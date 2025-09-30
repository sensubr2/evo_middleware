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

include $(SOURCE_LOCATION)/qtbrowser/code/launcher/event/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/launcher/loadingicon/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/launcher/cookies/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/launcher/keyboard/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/launcher/resourcemanager/src.mk
include $(SOURCE_LOCATION)/qtbrowser/code/bridge/src.mk

COMPONENT_C_FILES+=qtbrowser/code/launcher/browserapplication.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/qtbrowser.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/browserconfig.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/webview.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/EvoGraphicsWebView.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/webpage.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/EvoWebPlugin.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/EvoViewManager.cpp
COMPONENT_C_FILES+=qtbrowser/code/launcher/EvoViewFactory.cpp
ifeq ($(WEBDRIVER), on)
COMPONENT_C_FILES+=qtbrowser/code/launcher/EvoWebDriver.cpp
endif

##Generated files
COMPONENT_MOC_FILES+=qtbrowser/code/launcher/browserapplication.h
COMPONENT_MOC_FILES+=qtbrowser/code/launcher/webview.h
COMPONENT_MOC_FILES+=qtbrowser/code/launcher/EvoGraphicsWebView.h
COMPONENT_MOC_FILES+=qtbrowser/code/launcher/webpage.h
COMPONENT_MOC_FILES+=qtbrowser/code/launcher/EvoWebPlugin.h
COMPONENT_MOC_FILES+=qtbrowser/code/launcher/EvoViewFactory.cpp
###################
# End of Makefile #
###################
