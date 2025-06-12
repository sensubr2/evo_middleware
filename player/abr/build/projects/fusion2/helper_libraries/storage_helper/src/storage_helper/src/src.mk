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


#        storage_partition_management.c  \
#        storage_partition_format_usage_lnx.c

COMPONENT_C_FILES:=\
        storage_common.c                \
        storage_init.c                  \
        storage_storage_discovery.c     \
        storage_partition_session.c     \
        storage_partition_management.c  \
        storage_passthrough.c           \
        storage_power.c                 \
        storage_event_management.c      \
		storage_smart.c

COMPONENT_EXCLUDE_GCOV_C_FILES:=
	     
	
LNX_NON_DARWIN_SRC:=\
        lnux_non_darwin_nvram_sb.c   \
        storage_partition_format_usage_lnx.c

LNX_DARWIN_SRC:=\
	   lnux_darwin_nvram_sb.c \
        storage_partition_format_usage_lnx.c

STAR_KAON3204_BCM7335_LNUX_01_SRC:=\
        star_kaon3204_lnux_01_nvram_sb.c \
        storage_partition_format_usage_lnx.c

TMM_BCM_MIPS4K_LNUX_DARWIN_02_SRC:=\
		tmm_bcm_mips4k_linux_darwin_02_sb.c		\
		storage_partition_format_usage_lnx.c
		
PACE_BCM_MIPS4K_LNUX_GPVR_02_SRC:=\
        pace_bcm_mips4k_lnux_gpvr_02_nvram_sb.c   \
        storage_partition_format_usage_lnx.c

PACE_BCM_MIPS4K_LNUX_GPVR_01_SRC:=\
        pace_bcm_mips4k_lnux_gpvr_02_nvram_sb.c   \
        storage_partition_format_usage_lnx.c

SKYD_PACE866S_BCM7335_LNUX_01_SRC:=\
        pace_bcm_mips4k_lnux_gpvr_02_nvram_sb.c   \
        storage_partition_format_usage_lnx.c
        
		
HMX_BCM_MIPS4K_LNUX_EPVRCAB_01_SRC:=\
        hmx_bcm_mips4k_lnux_epvrcab_01_nvram_sb.c   \
        storage_partition_format_usage_lnx.c

SKYD_PACE_ST7405_LNUX_01_SRC:=\
        hmx_bcm_mips4k_lnux_epvrcab_01_nvram_sb.c   \
        storage_partition_format_usage_lnx.c
        
HMX_BCM_MIPS4K_LNUX_EPVRSAT_01_SRC:=\
        pace_bcm_mips4k_lnux_gpvr_02_nvram_sb.c   \
        storage_partition_format_usage_lnx.c

PACE_BCM_MIPS4K_LNUX_PRHD_01_SRC:=\
        pace_bcm_mips4k_lnux_prhd_01_pluto2_nvram_sb.c   \
        storage_partition_format_usage_lnx.c	
        
PHI_STM_ST20_OS20_GNS_01_SRC:=\
        phi_stm_st20_os20_gns_01_nvram_sb.c         \
        storage_partition_format_usage_bsd.c
        
SAM_STM_ST20_OS20_GNS_01_SRC:=\
        sam_stm_st20_os20_gns_01_nvram_sb.c         \
        storage_partition_format_usage_bsd.c

WIN_SRC:=\
        nds_intel_x86_win_stbs_01_nvram_sb.c        \
        storage_partition_format_usage_win.c

		
UPCH_SAMVGW_INTELGRV_LNUX_01_SRC:=\
         upch_samvgw_intelgrv_lnux_01_nvram_sb.c \
        storage_partition_format_usage_lnx.c   

ifneq (,$($(NDS_PLATFORM)_SRC))
	COMPONENT_C_FILES+= $($(NDS_PLATFORM)_SRC)
else
        ifeq "$(findstring _WIN_STBS,$(NDS_PLATFORM))" "_WIN_STBS"
                        COMPONENT_C_FILES+= $(WIN_SRC)
        else
                ifeq (TRUE,$(STORAGE_USE_LNX_NON_DARWIN_NVRAM_SB))
                	COMPONENT_C_FILES+= $(LNX_NON_DARWIN_SRC)
                else
                	COMPONENT_C_FILES+= $(LNX_DARWIN_SRC)
                endif
        endif
endif

###################
# End of Makefile #
###################
