#############################################################################
#  Copyright (c) 2006  : NDS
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
#  Description  :  List of C sources for captions module of core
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


#COMPONENT_C_FILES+=apicc.c
COMPONENT_C_FILES+=ccdebug.c
COMPONENT_C_FILES+=packet.c
COMPONENT_C_FILES+=decoder.c
COMPONENT_C_FILES+=parser.c
COMPONENT_C_FILES+=gfxwrap.c
COMPONENT_C_FILES+=transcod.c
COMPONENT_C_FILES+=datastrm.c
COMPONENT_C_FILES+=coding.c
COMPONENT_C_FILES+=timer.c
COMPONENT_C_FILES+=ccbuffer.c
COMPONENT_C_FILES+=ccutil.c
COMPONENT_C_FILES+=ccmpool.c
COMPONENT_C_FILES+=service.c
COMPONENT_C_FILES+=trans.c
COMPONENT_C_FILES+=transmux.c
COMPONENT_C_FILES+=transpar.c
COMPONENT_C_FILES+=coretra.c
COMPONENT_C_FILES+=datafilt.c
COMPONENT_C_FILES+=datafbuf.c
COMPONENT_C_FILES+=control.c
COMPONENT_C_FILES+=cctask.c
COMPONENT_C_FILES+=ccgfxren.c
COMPONENT_C_FILES+=ccgfx.c
COMPONENT_C_FILES+=ndsgfx.c
COMPONENT_C_FILES+=ccfont.c

###################
# End of Makefile #
###################
