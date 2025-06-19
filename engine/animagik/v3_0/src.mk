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
#  Description  :  Script to define C source files for compiling graphics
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

COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axabstractanimation.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axanimator.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axbasicanimation.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axclient.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axclipeffect.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axdelayedanimation.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axeffectcontroller.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axeffectlist.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axfadeeffect.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/aximage.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axsys.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axinterpolator.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axlogger.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axbase.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axmultiframeeffect.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axnonsharedsurf.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axsharedsurf.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axparallelanimation.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axrectangleeffect.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axrender.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axsequentialanimation.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axutil.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axwindoweffect.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axmoveeffect.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axtransitioncontroller.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/axloopanimation.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/ax3dbasicanim.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/core/ax3dsys.cpp

COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/ax3dbasicanimif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/ax3dhostif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axabsanimif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axanimatorif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axbasicanimif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axclientif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axdelayanimif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axeffectif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axgroupanimif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axhostif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/hostif/axloopanimif.cpp
COMPONENT_C_FILES+=$(SOURCE_OFFSET)v3_0/axversion.c

###################
# End of Makefile #
###################
