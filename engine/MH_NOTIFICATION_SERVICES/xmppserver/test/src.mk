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


COMPONENT_C_FILES := main.c
COMPONENT_C_FILES += libstrophe/src/auth.c
COMPONENT_C_FILES += libstrophe/src/conn.c
COMPONENT_C_FILES += libstrophe/src/ctx.c
COMPONENT_C_FILES += libstrophe/src/event.c
COMPONENT_C_FILES += libstrophe/src/handler.c
COMPONENT_C_FILES += libstrophe/src/hash.c
COMPONENT_C_FILES += libstrophe/src/jid.c
COMPONENT_C_FILES += libstrophe/src/md5.c
COMPONENT_C_FILES += libstrophe/src/parser_expat.c
COMPONENT_C_FILES += libstrophe/src/sasl.c
COMPONENT_C_FILES += libstrophe/src/sha1.c
COMPONENT_C_FILES += libstrophe/src/snprintf.c
COMPONENT_C_FILES += libstrophe/src/sock.c
COMPONENT_C_FILES += libstrophe/src/stanza.c
COMPONENT_C_FILES += libstrophe/src/thread.c
COMPONENT_C_FILES += libstrophe/src/tls_dummy.c
COMPONENT_C_FILES += libstrophe/src/util.c
COMPONENT_C_FILES += ../src/server/luaexpat/expat-src/xmlparse.c ../src/server/luaexpat/expat-src/xmlrole.c ../src/server/luaexpat/expat-src/xmltok.c


###################
# End of Makefile #
###################
