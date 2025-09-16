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
#  Description  :  Script to define C source files for compiling media_services
#                  MCM component library - mock version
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

COMPONENT_C_FILES := \
	alter.c \
	analyze.c \
	attach.c \
	auth.c \
	btree.c \
	build.c \
	callback.c \
	complete.c \
	date.c \
	delete.c \
	expr.c \
	func.c \
	hash.c \
	insert.c \
	legacy.c \
	main.c \
	opcodes.c \
	os.c \
	os_os2.c \
	os_xtv.c\
	os_win.c\
	pager.c \
	parse.c \
	pragma.c \
	prepare.c \
	printf.c \
	random.c \
	select.c \
	table.c \
	tclsqlite.c \
	tokenize.c \
	trigger.c \
	update.c \
	utf.c \
	util.c \
	vacuum.c \
	vdbe.c \
	vdbeapi.c \
	vdbeaux.c \
	vdbefifo.c \
	vdbemem.c \
	vtab.c\
	where.c \
	workaround_posix.c\
	
	

###################
# End of Makefile #
###################
