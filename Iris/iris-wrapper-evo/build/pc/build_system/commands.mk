#############################################################################
#  Copyright (c) 2020  : SYNAMEDIA
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in SYNAMEDIA Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  commands.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script for defining common commands
#
###############################################################################
#
#  Modification History
#  --------------------
#
#  Preliminary version
#
##############################################################################
#
#  Symbols defined in this script
#  ------------------------------
#  Name                         Description
#  ----                         -----------
#  COMMANDS_CP                  NDS implementation of cp shell command
#  COMMANDS_RM                  NDS implementation of rm -f shell command
#  COMMANDS_RMDIR               NDS implementation of rm -Rf shell command
#  COMMANDS_MV                  NDS implementation of mv shell command
#  COMMANDS_MKDIR               NDS implementation of mkdir or mkdir.exe shell command
#  COMMANDS_MKDIR_EX            NDS implementation of mkdir -p shell command
#
##############################################################################
##################################################################
#
# Common Commands which should be used.
#
##################################################################

COMMANDS_CP     := cp
COMMANDS_RM     := rm -f
COMMANDS_RMDIR  := rm -Rf
COMMANDS_MV     := mv
COMMANDS_SETENV := export
COMMANDS_LN     := ln -sf
COMMANDS_MKDIR  := mkdir -p


##################################################################
# copy options:
#       b: backup the existing files
#       u: do not replace file if newer
#       R: recursive copy
#       L: copy the target of the link (useful on linux)
# usually people want to use this options when copying in order to avoid "permission denied" errors
##################################################################
CP_OPTIONS := -fRL

#
## Preserved for LEGACY reasons
#

COMMANDS_MKDIR_EX = $(COMMANDS_MKDIR) $(1)

##################################################################
# Find command. -noleaf is required so that the linux find
# command can search a windows directory.
# Syntax is $(call COMMANDS_FIND,<path>,<options>).
##################################################################

COMMANDS_FIND = find $(1) -noleaf $(2)

##################################################################
# End of File.
##################################################################

