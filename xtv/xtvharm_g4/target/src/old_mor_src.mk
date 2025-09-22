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

COMPONENT_C_FILES := \
        harmonizer \
        xcom \
        xcomsend \
        xcomrcv \
        harmutil \
        filetransfer \
        fsmessageparser \
        fsbastests \
				fsbastestsApi \
        fslowtests \
        fsadvtests \
        xtvfsadvtests \
        fsautotests \
        xhdebug \
        playrecordparser \
        xtvliteh \
        rbtest \
        xhverifier \
        destest \
        devmgr \
        castub \
        old_mor_xtvserstubs \
        tdatestubs \
        xcomsockglue \
	corestubs 
ifeq ($(XADS), on)
COMPONENT_C_FILES +=	pmtparser \
	ple_config \
	dsm_dummy
endif
ifeq ($(XTVFS), stub)
COMPONENT_C_FILES += xtvfs_stub
endif

################################################
# Common flags for clear and scrambled
################################################

#flags taken from makefile, but are common to clear and scrambled
CPPFLAGS_HARM = \
	FILETRANSFER_LIB \
	FSTEST_LIB \
	PHASE_3_1 \
	WITH_FS_RETURN_CALLED_API \
	DES_TEST_LIB \
	USING_TDATE \
	PLAYRECORD_TEST_LIB \
	INC_METADATA 

#debug definitions
CPPFLAGS_HARM += \
    USE_XDEBUG_LOG \
    DBG_VIA_XTV_HARM_TRACE

#Platform specific: taken from platforms/mordvblinux.inc
CPPFLAGS_HARM += \
    IS_LITTLE_ENDIAN \
    __LITTLE_ENDIAN \
    _XOPEN_SOURCE=600 \
    MIPS \
    PLATFORM_bcm97038 \
    CDI_IOCTL_DEFINITIONS="\"/cygdrive/k/toolchain-7401/nds/inc/ioctl_magic.h\"" \
    _NO_REDEF_ \
    HARM_POWER_STATE_SUPPORT \
    HARM_HDD_HEALTH_SUPPORT  \
    XH_RHI_COMMON_RASP_EVENT \
    DVB_PLATFORM \
    SOCKET_GLUE_SERVER \
    IP_ADDRESS_PLATFORM \
    RASP_BUILD_LEGACY \
    META_BUILD_LEGACY 

#was defined in harmonizer porting layer, instead of 
#in platforms/mordvblinux.inc
CPPFLAGS_HARM += UCOS

#default is to run with real verifier
ifndef VERIF
VERIF=real
endif


ifeq ($(VERIF), real)
################################################
# PlayRecord scrambled (real verifier)
################################################
CPPFLAGS_HARM += MOR_PLATFORM\
	HARM_PLAYREC_SCR \
	INC_VERIFIER \
	VERIFIER_IMPLEMENTS_METACA_CONTROLFUNCTION
else
ifeq ($(VERIF), stub)
################################################
# PlayRecord clear (stubbed verifier)
################################################
CPPFLAGS_HARM += \
	HARM_PLAYREC_CLR
else
# error - unknown flag 
$(warning VERIF=$(VERIF) is not valid)
$(warning To compile with real VERIFIER define VERIF=real)
$(warning To compile with stub VERIFIER define VERIF=stub)
$(error )
endif 
endif



###################
# End of Makefile #
###################
