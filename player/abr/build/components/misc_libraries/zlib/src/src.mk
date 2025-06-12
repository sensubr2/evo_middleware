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
#  Description  :  Script to define C source files for compiling itvmgr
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
##############################################################################

COMPONENT_C_FILES :=	\
		adler32.c	\
		compress.c	\
		crc32.c		\
		deflate.c	\
		inffast.c	\
		inflate.c	\
		inftrees.c	\
		trees.c		\
		uncompr.c	\
		zutil.c \
		zlib_util.c \
		zlib_version.c \
		gzclose.c	\
		gzread.c	\
		gzwrite.c	\
		gzlib.c	\
		minizip/zip.c \
		minizip/iofusion.c \
		minizip/unzip.c \
		minizip/ioapi.c \

#		gzio.c \
#		minizip/mztools.c \


ifeq (NDS_INTEL_X86_WIN_STBS_01, $(NDS_PLATFORM))
#COMPONENT_C_FILES += minizip/iowin32.c
endif

###################
# End of Makefile #
###################
