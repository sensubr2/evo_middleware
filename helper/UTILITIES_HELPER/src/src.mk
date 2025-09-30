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

COMPONENT_C_FILES:=\
	utils_int_management.c \
	utils_dirio.c \
	utils_version.c \
	utils_longlong.c \
	utils_priv.c \
	utils_xdirectory_lnx.c	\
	utils_xstrlcat.c \
	utils_xstrlcpy.c


LNX_SRC:=\
	utils_mcast_lnx.c \
	utils_proc.c	\
	utils_raw_socket_lnx.c \
	utils_large_file_handling_lnx.c \
	utils_mprotect.c \
	utils_sockopt.c	\
	utils_xchroot.c	\
	utils_xpthread_lnx.c

WIN_SRC:=\
	utils_mcast_wnd.c \
	utils_large_file_handling_win.c \
	utils_raw_socket_wnd.c \
	utils_mprotect_win.c \
	utils_xpthread_wnd.c

COMPONENT_EXCLUDE_GCOV_C_FILES:=\
	utils_longlong.c
         
PHI_STM_ST20_OS20_GNS_01_SRC:=\
        utils_large_file_handling_bsd.c
SAM_STM_ST20_OS20_GNS_01_SRC:=\
	utils_large_file_handling_bsd.c

ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_01)
    COMPONENT_C_FILES+= $(WIN_SRC)
else
	ifeq ($(NDS_PLATFORM), NDS_INTEL_X86_WIN_STBS_02)
    		COMPONENT_C_FILES+= $(WIN_SRC)
	else
	    ifeq ($(NDS_PLATFORM), PHI_STM_ST20_OS20_GNS_01)
	        COMPONENT_C_FILES+= $(PHI_STM_ST20_OS20_GNS_01_SRC)
	    else
	        ifeq ($(NDS_PLATFORM), SAM_STM_ST20_OS20_GNS_01)
	            COMPONENT_C_FILES+= $(SAM_STM_ST20_OS20_GNS_01_SRC)	       
	        else
	            COMPONENT_C_FILES+= $(LNX_SRC)
	        endif
	    endif
	endif
endif            
###################
# End of Makefile #
###################

