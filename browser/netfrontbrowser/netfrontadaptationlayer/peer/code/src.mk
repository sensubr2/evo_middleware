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

include $(SOURCE_LOCATION)/netfrontadaptationlayer/peer/code/memory/src.mk

COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/NetFrontPeerDns.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/NetFrontPeerImage.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/NetFrontPeerNet.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/netfrontSlimPeer.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/netfrontWavePeer.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/peerStubs.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/SlimDebugPeer.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/netfrontopacity.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/nfextdecode.c

COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/cehtml/nfcehtml.c
COMPONENT_C_FILES+=netfrontadaptationlayer/peer/code/html5/nfvideotagpeer.c

###################
# End of Makefile #
###################
