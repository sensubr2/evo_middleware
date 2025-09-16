#/******************************************************************************\
#  Copyright (C) 2006  : NDS Ltd.

#  P R O P R I E T A R Y        C O N F I D E N T I A L

#  The copyright of this document is vested in NDS Ltd. without whose prior
#  written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.

#  ===========================================================================
#  \Common Makefile for Metadata Indexer. 
#  ===========================================================================
#  VSS file:    $Workfile: $    $Revision: $
#  VSS last change:    $Author: $    $Date: $    $Modtime: $

#\******************************************************************************/

#
# sub-components that this component relies on, if such exist
# the components must be compiled before this one
#
DEPENDANT_COMPONENTS := \

# redefine or add variables received from the makefile that called us
# so that we could add more compiler flags needed specifically
# for this component.
#
#CPPDEFINES += \

#
# source files
#
SRCS := \
meta_alm.c \
meta_buf.c \
meta_cfg.c \
meta_dar.c \
meta_fil.c \
meta_idv.c \
meta_ind.c \
meta_man.c \
meta_mem.c \
meta_mfs.c \
meta_mit.c \
meta_mst.c \
meta_mw.c  \
meta_params.c \
meta_prp.c \
meta_rpl.c \
meta_srv.c \
meta_stb.c \
meta_sup.c \
meta_utl.c \
meta_var.c \
msm_indexer.c \
msm_rasp.c \
meta_utc.c \
meta_fs.c \
meta_fs_xtvfs.c \
carng_range.c \
carng_util.c

#meta_rsp.c \

# the same "ifeq"s exist also in the makefile
ifneq ($(findstring FUSION_DRM_SUPPORTED,${FUSION_PROFILE_DEFINES}),)
ifneq ($(findstring HOME_NETWORK_STREAMING_SERVER,${FUSION_PROFILE_DEFINES}),)
	SRCS += meta_aud.c \
	meta_iup.c
endif
endif

# the same "ifeq"s exist also in the makefile
# hack for ETHAN, GET and CANAL_D since DRM is not set yet
ifeq (GET_PACED067_BCM7424_LNUX_01, $(NDS_PLATFORM))
	SRCS += meta_aud.c \
	meta_iup.c
endif
ifeq (CANALD_KAONCO1200S_BCM7424_LNUX_01, $(NDS_PLATFORM))
	SRCS += meta_aud.c \
	meta_iup.c
endif
ifeq (CANALD_KAONCO1200C_BCM7356_LNUX_01, $(NDS_PLATFORM))
	SRCS += meta_aud.c \
	meta_iup.c
endif

ifeq (DARWIN_SKY97425_BCM7425_LNUX_01, $(NDS_PLATFORM))
       SRCS += meta_aud.c \
       meta_iup.c
endif
ifeq (ETHAN_SKYH410_STMONACO_LNUX_01, $(NDS_PLATFORM))
       SRCS += meta_aud.c \
       meta_iup.c
endif


# similar "ifeq"s exist also in the makefile
VIDEO_GUARD=$(filter FUSION_CA_VIDEOGUARD_SUPPORTED , $(FUSION_PROFILE_DEFINES))
PDL_BDL=$(filter FUSION_BDL_SUPPORTED FUSION_PDL_SUPPORTED , $(FUSION_PROFILE_DEFINES))
ifneq ($(and $(PDL_BDL),$(VIDEO_GUARD)),)
	SRCS += meta_pdl.c \
	meta_pmt.c \
	meta_pdl_prj.c \
	meta_srv_prj.c
endif

# the same "ifeq"s exist also in the makefile
ifeq ($(findstring HOME_NETWORK_SHARED_PLANNER_SERVER, $(FUSION_PROFILE_DEFINES)), HOME_NETWORK_SHARED_PLANNER_SERVER)
	SRCS += meta_export.c 
endif

#$(info from src.mk $$SRCS is [${SRCS}])
