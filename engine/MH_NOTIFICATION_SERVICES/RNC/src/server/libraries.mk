#
# Copyright (c) NDS Limited 2005
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# NDS Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with NDS Limited.
# Use of this material without an express licence from NDS Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.
#

ifeq ($(NDS_BUILD_SYSTEM), FUSION)
LIBRARIES_DIR_rnc_server := darwin_system_platform_components/rnc/src/server
LIBRARIES_DIR_rnc_client := darwin_system_platform_components/rnc/src/client
LIBRARIES_DIR_rnc_common := darwin_system_platform_components/rnc/src/common
LIBRARIES_DIR_asn1_tms_msg := darwin_system_platform_components/rnc/src/server/gen/tms_msg_asn1_decoder
LIBRARIES_DIR_rnc_gen := darwin_system_platform_components/rnc/src/server/gen
LIBRARIES_DIR_rnc_$(RNC_MK_MW) := darwin_system_platform_components/rnc/src/server/$(RNC_MK_MW)
LIBRARIES_DIR_rnc_common_$(RNC_MK_MW) := darwin_system_platform_components/rnc/src/common/$(RNC_MK_MW)
LIBRARIES_DIR_rnc_xcl := darwin_system_platform_components/rnc/src/xcl
LIBRARIES_OUTDIR_rnc_xcl := darwin_system_platform_components/rnc/src/xcl
ifeq ($(NDS_PLATFORM),$(findstring $(NDS_PLATFORM), BLD_NDS_GOOGLE_ARM5_AND_01 BLD_NDS_GOOGLE_SDK_AND_01 BLD_NDS_GOOGLE_X86_AND_01))
LIBRARIES_DIR_rnc_test_server := darwin_system_platform_components/rnc/test/server/android
endif
else
ifeq ($(NDS_BUILD_SYSTEM), EVOLUTION)
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk

LIBRARIES_MAKEDIR_rnc_server := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server
LIBRARIES_OUTDIR_rnc_server := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server

LIBRARIES_MAKEDIR_rnc_client := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/client
LIBRARIES_OUTDIR_rnc_client := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/client

LIBRARIES_MAKEDIR_rnc_common :=  $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/common
LIBRARIES_OUTDIR_rnc_common :=  $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/common

LIBRARIES_MAKEDIR_asn1_tms_msg := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/gen/tms_msg_asn1_decoder
LIBRARIES_OUTDIR_asn1_tms_msg := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/gen/tms_msg_asn1_decoder

LIBRARIES_MAKEDIR_rnc_gen := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/gen
LIBRARIES_OUTDIR_rnc_gen := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/gen

LIBRARIES_MAKEDIR_rnc_evo := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo
LIBRARIES_OUTDIR_rnc_evo :=$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo

ifeq ($(REF_API),on)
LIBRARIES_MAKEDIR_rnc_payload := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo/payload
LIBRARIES_OUTDIR_rnc_payload :=$(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/server/evo/payload
endif

LIBRARIES_MAKEDIR_rnc_common_evo := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/common/evo
LIBRARIES_OUTDIR_rnc_common_evo := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/common/evo

LIBRARIES_MAKEDIR_rnc_xcl := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/xcl
LIBRARIES_OUTDIR_rnc_xcl := $(LIBRARIES_SRCDIR_MH_NOTIFICATION_SERVICES)/RNC/src/xcl

endif
endif


