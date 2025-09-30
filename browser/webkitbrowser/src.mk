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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

include $(SOURCE_LOCATION)/qtbrowser/src.mk
include $(SOURCE_LOCATION)/utils/code/src.mk

ifeq ($(FEATURE_WEBKIT_LEGACY_PLUGINS), used)
include $(SOURCE_LOCATION)/npapiplugin/src.mk
endif

ifeq ($(JSPA), on)
include $(SOURCE_LOCATION)/jspa/src.mk
endif

#####################
## End of Makefile ##
#####################
