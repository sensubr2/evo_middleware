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
#  Description  :  Script to define C source files for compiling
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
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled,
#                       including relative path
#
##############################################################################

COMPONENT_C_FILES := pbag.c
COMPONENT_C_FILES += polymorphic_pbag.c
COMPONENT_C_FILES += live_pbag.c
COMPONENT_C_FILES += play_pbag.c
COMPONENT_C_FILES += dtune_pbag.c
COMPONENT_C_FILES += liveinfo_pbag.c
COMPONENT_C_FILES += dtuneinfo_pbag.c
COMPONENT_C_FILES += ppc_pbag.c
COMPONENT_C_FILES += rb_pbag.c


###################
# End of Makefile #
###################
