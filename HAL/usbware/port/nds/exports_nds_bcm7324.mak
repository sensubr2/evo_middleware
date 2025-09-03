# (c) 2011 Jungo Ltd. All Rights Reserved. Jungo Confidential

NDS_SOURCES_DRIVE = k:
TOOL_CHAIN = $(NDS_SOURCES_DRIVE)/Sde5.03/bin
USBWARE_TARGET_PATH = \
     $(NDS_SOURCES_DRIVE)/hdi/HWBC01ZS/epg/debug/components/$(LIBRARIES_SRCDIR_core_4_0)/usbware/

NDS_RUNMAKE = ./make_bcm7324.bat

C_FLAGS += -v \
        -gdwarf+ \
        -O0 \
        -EL \
        -G 0 \
        -mcpu=4kc \
        -mips32 \
        -msoft-float \
        '-Afloat(soft)' \
        -nostdinc \
        -nostdlib \
        -Wimplicit \
        -c \
        -mno-check-zero-division \
        -DBCM7324 \
        -DBRCM_FLASH=1 \
        -DLANGUAGE_C \
        -DCPU=MIPS32 \
        -DR4000 \
        -D_CC3 \
        -D_C_STRUCT_ \
        -DROM_TEXT_ADRS=0x80010000 \
        -DSTACK_ADRS=0x81000000 \
        -DCHIP=BCM503_32 \
        -DSDE_05_03 \
        -DENABLE_XTV6_SUPPORT \
        -DPURCHASE_DATA_WITH_BUNDLE \
        -DDEBUG \
        -DNDS_CORE_BUILD \
        -DMHCORE_BUILD_TYPE="\"debug\"" \
        -DMHCORE_BUILD_TARGET="\"HWBC01ZS\"" \
        -DAPI=40 \
        -DHDI=40 \
        -DCORE=40 \
        -DENABLE_JUNGO_USB_SUPPORT \
        -DENABLE_JUNGO_USB_ECM_SUPPORT \
        -DHTTPC_USED \
        -DIP_STACK_USED \
        -DTRECK_USED \
        -DCMM_USED \
        -DNVRAM_MANAGER_SUPPORTED \
        -DOFS_USED \
        -DDSMCC_USED \
        -DPORT_GROUP_COMMAND_USED \
        -DHEAPSIZE=2560*1024 \
        -DEIT_MAX_CMM_MEM_USAGE=0 \
        -DOFS_MAX_CACHE_SIZE=370 \
        -D_POSIX_SOURCE \
        -DOPPV_IDENTIFIER \
        -DNUM_OF_EIT_SC_SUB_TABLES=500 \
        -DDRAMSpace=0x8000000 \
        -DCDB_MAX_MEMORY_ALLOCATED=0x800000 \
        -DCDB_MEMORY_UPPER_LMT_PERCENT=80 \
        -DALLOW_CLEAR_DSMCC \
        -DFFS_USED \
        -DGRAPHICS_DV3_USED \
        -DEITSC_FAST_LOAD=1 \
        -DGIFDECODE_USED \
        -DGFXTASK_USED \
        -DCDB_USED \
        -DCDB_SINGLE_MEMORY \
        -DTHIRD_PARTY_SERVICES \
        -DENABLE_SATCR_SUPPORT \
        -DENHANCED_BOOTLOADER \
        -DPNGDECODE_USED \
        -DPSEUDO_PF \
        -DEPG_INFO_BITS \
        -DENABLE_CORE_DBG \
        -DDEBUG_STRINGS_TO_RS232 \
        -DDISABLE_IP_INIT_TO_ZERO_FOR_DEBUG \
        -DCONFIG_TYPES


C_INCLUDES_BSP += \
        -Ik:/Sde5.03/sde/Include \
        -Ik:/MHC_BuildTree/components/$(LIBRARIES_INCDIR_hdi_4_0) \
        -Ik:/MHC_BuildTree/components/$(LIBRARIES_INCDIR_api_4_0) \
        -Ik:/MHC_BuildTree/components/kernel2 \
        -Ik:/MHC_BuildTree/components/$(LIBRARIES_INCDIR_core_4_0) \
        -Ik:/MHC_BuildTree/components/verifier/include \
        -Ik:/MHC_BuildTree/components/$(LIBRARIES_SRCDIR_core_4_0)/treck/code 

C_INCLUDES += -I$(TOPDIR)/vendor/nds/include/ -I$(TOPDIR)/vendor/nds/bharti/ \
              $(C_INCLUDES_BSP)

CC = $(TOOL_CHAIN)/sde-gcc.exe 
LD = $(TOOL_CHAIN)/sde-ld.exe
AR = $(TOOL_CHAIN)/sde-ld.exe

L_FLAGS = -r -EL
LD_OUT_FLAG = -o
AR_FLAGS = $(L_FLAGS)
AR_OUT_FLAG = $(LD_OUT_FLAG)

OBJ_EXT = o
LIB_EXT = a
MODULE_EXT = .a

