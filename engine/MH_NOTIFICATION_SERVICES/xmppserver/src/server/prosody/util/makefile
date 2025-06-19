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
#  File Name    :  makefile
#  Version      :
#  Type of file :  makefile
#  Description  :  builder of RMF Server library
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
#  Symbols defined in this script
#  --------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_NAME                       Name of the component library
#  COMPONENT_INCLUDE_PATHS              Include path for headers used by this component
#  COMPONENT_CC_DEFINES                 Compiler defines for this component
#  COMPONENT_OUTPUT_PATH                Path where the library will be stored
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  COMPONENT_C_FILES                    List of ".c" files to be compiled
#  NDS_BUILD_ROOT                       Build root directory
#  NDS_PLATFORM                         Platform name
#  NDS_ROOT                             Root directory
#
##############################################################################

#*********************************************************
# IMPORTANT: Must be the first definition in the file
# If COMPONENT_NAME is changed, other component level
# makefiles, project.mk and libraries.mk  may also need to
# be updated
#*********************************************************
COMPONENT_NAME := util
# This include must be right after the component name
ifeq ($(NDS_BUILD_SYSTEM), FUSION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/build_options.mk
include ../../common_defs.mk
endif

ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
COMPONENTS_DIR:= $(NDS_ROOT)/components
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/defines.mk
include ../../common_defs.mk

LOCAL_PLATFORM_CC_FLAGS+=-fPIC
PROJECT_SHARED_LIBS+=util

COMPONENT_PROSODY_UTIL_OUTDIR:= $(NDS_BUILD_ROOT)/components/notification_services/xmppserver/src/server/prosody/icu
LIBRARIES_OUTDIR_util = notification_services/xmppserver/src/server/prosody/util
endif

include src.mk
NDS_CODE_ORIGIN=TI
NDS_LINK_TYPE_util=shared


#SSL
COMPONENT_CC_DEFINES := 
#Common to both IP_SECURE_SOCKETS_CONFIG_1  and IP_SECURE_SOCKETS_CONFIG_2
COMPONENT_CC_DEFINES += ENABLE_MULTI_THREAD_SUPPORT
COMPONENT_CC_DEFINES += OPENSSL_THREADS
COMPONENT_CC_DEFINES += _REENTRANT
COMPONENT_CC_DEFINES += DSO_DLFCN
COMPONENT_CC_DEFINES += HAVE_DLFCN_H
COMPONENT_CC_DEFINES += L_ENDIAN
COMPONENT_CC_DEFINES += TERMIO
COMPONENT_CC_DEFINES += OPENSSL_NO_KRB5
COMPONENT_CC_DEFINES += OPENSSL_NO_CAMELLIA
COMPONENT_CC_DEFINES += OPENSSL_NO_GMP
COMPONENT_CC_DEFINES += OPENSSL_NO_MDC2
COMPONENT_CC_DEFINES += OPENSSL_NO_RC2
COMPONENT_CC_DEFINES += OPENSSL_NO_RC4
COMPONENT_CC_DEFINES += OPENSSL_NO_RC5
COMPONENT_CC_DEFINES += OPENSSL_NO_IDEA
COMPONENT_CC_DEFINES += OPENSSL_NO_RFC3779
COMPONENT_CC_DEFINES += OPENSSL_NO_DYNAMIC_ENGINE
COMPONENT_CC_DEFINES += OPENSSL_NO_ENGINE
COMPONENT_CC_DEFINES += OPENSSL_NO_MD2
COMPONENT_CC_DEFINES += NO_WINDOWS_BRAINDEATH
COMPONENT_CC_DEFINES += OPENSSL_NO_OCSP
COMPONENT_CC_DEFINES += OPENSSL_NO_EC
COMPONENT_CC_DEFINES += OPENSSL_NO_ECDH
COMPONENT_CC_DEFINES += OPENSSL_NO_ECDSA
COMPONENT_CC_DEFINES += OPENSSL_NO_ASM
COMPONENT_CC_DEFINES += OPENSSL_NO_COMP
COMPONENT_CC_DEFINES += OPENSSL_NO_SEED
COMPONENT_CC_DEFINES += OPENSSL_NO_CMS
COMPONENT_CC_DEFINES += NO_SYS_PARAM_H
COMPONENT_CC_DEFINES += OPENSSL_NO_PSK

COMPONENT_CC_DEFINES += OPENSSL_NO_JPAKE
COMPONENT_CC_DEFINES += OPENSSL_NO_STORE

#ifndef OPENSSL_NO_EC_NISTP_64_GCC_128
# define OPENSSL_NO_EC_NISTP_64_GCC_128
#endif
#ifndef OPENSSL_NO_KRB5
# define OPENSSL_NO_KRB5
#endif
#ifndef OPENSSL_NO_MD2
# define OPENSSL_NO_MD2
#endif
#ifndef OPENSSL_NO_RC5
# define OPENSSL_NO_RC5
#endif
#ifndef OPENSSL_NO_RFC3779
# define OPENSSL_NO_RFC3779
#endif
#ifndef OPENSSL_NO_SCTP
# define OPENSSL_NO_SCTP
#endif
#ifndef OPENSSL_NO_SLIB
# define OPENSSL_NO_SLIB
#endif
#ifndef OPENSSL_NO_STORE
# define OPENSSL_NO_STORE
#endif


COMPONENT_CC_DEFINES += USE_STRINGPREP_ICU
COMPONENT_INCLUDE_PATHS += \
    ./ssl/crypto/    \
    ./ssl/           \
    ./ssl/crypto/asn1/ \
    ./ssl/crypto/dsa/ \
    ./ssl/crypto/evp/ \
    ./ssl/crypto/ec/ \
    ./ssl/crypto/ecdh/ \
    ./ssl/crypto/rc2/ \
    ./ssl/crypto/rc4/ \
    ./ssl/crypto/ecdsa/ \
    ./ssl/crypto/md2/ \
    ./ssl/crypto/mdc2/	\
    ./ssl/crypto/modes/	\
    ./ssl/include/	\
	$(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/	\
	$(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/io	\
	$(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/i18n	\
	$(COMPONENT_XMPPSERVER_THIRDPARTY)/c-package/icu/source/common/

COMPONENT_PROCESS_OPTIONS_ADD += -L$(COMPONENT_PROSODY_UTIL_OUTDIR)/icu-$(NDS_PLATFORM)/lib -licudata -licuuc 
#COMPONENT_PROCESS_OPTIONS_ADD += -L$(VOB_ROOT)/MHC_SSL/openssl -lcrypto

#************************************************************************
# DO NOT EDIT BELOW THIS LINE
#************************************************************************

include $(NDS_ROOT)/library.mk



###################
# End of makefile #
###################


