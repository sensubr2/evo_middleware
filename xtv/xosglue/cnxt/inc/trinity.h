/******************************************************************************/
/*                   CONEXANT PROPRIETARY AND CONFIDENTIAL                    */
/*                        SOFTWARE FILE/MODULE HEADER                         */
/*                 Copyright Conexant Systems Inc. 2004-2005                  */
/*                                 Austin, TX                                 */
/*                            All Rights Reserved                             */
/******************************************************************************/
/*
 * Filename:        TRINITY.H
 *
 *
 * Description:     Public header file defining hardware-specific values
 *                  (such as register addresses, bit definitions, etc.)
 *                  for Trinity.
 *
 *
 * Author:          Dave Wilson
 *
 ******************************************************************************/
/* $Id: trinity.h,v 1.206, 2005-11-11 21:56:57Z, Adrian Kwong$
 ******************************************************************************/

#ifndef _TRINITY_H_
#define _TRINITY_H_

/* Setup FLAG for Linux Kernel Builds vs. normal Edwards builds */
#if !defined (__STBCFG_H__) && defined (__KERNEL__)
   #define ENABLE_LINUX_KERNEL_CODE 1

#else
   #define ENABLE_LINUX_KERNEL_CODE 0

#endif

/****************************************************************************/
/* This header contains definitions for all registers and their contents as */
/* both #defines and C-bitfield types.  Compiler directives are used to     */
/* control the module definitions included.                                 */
/*                                                                          */
/* Naming conventions                                                       */
/* ------------------                                                       */
/*                                                                          */
/* Definitions of register addresses are relative to a base address         */
/* for the module. Base addresses are defined as xxx_BASE where xxx is      */
/* module identifier listed below.                                          */
/*                                                                          */
/* Register address xxx_<description>_REG                                   */
/*                                                                          */
/* Register definition typedef xxx_<description> (ie. register address      */
/* without the _REG).                                                       */
/*                                                                          */
/* For example the Display Refresh Module control register is at address    */
/* DRM_CONTROL_REG and is accessed using C type DRM_CONTROL.                */
/*                                                                          */
/* Module Identifiers                                                       */
/* ------------------                                                       */
/*                                                                          */
/* Definitions are grouped by device under the following headings:          */
/*                                                                          */
/* Device                      Prefix                                       */
/* ------                      ------                                       */
/*          ..... PERIPHERALS .....                                         */
/* HSX control                  HSX_                                        */
/* PCI registers                PCI_                                        */
/* System Controller and Reset  RST_                                        */
/* Serial UARTS                 SER_                                        */
/* Timers                       TIM_                                        */
/* PLL control                  PLL_                                        */
/* Interrupt controller         ITC_                                        */
/* GPIO                         GPI_                                        */
/* IIC                          I2C_ and CNXT_IIC_                          */
/* DDR memory controller        DDR_                                        */
/* Deinterlacer                 DNT_                                        */
/* Display Refresh Module       DRM_ and CNXT_DRM_                          */
/* TV encoders                  ENC_, TVENC_, HDMI_ ENCTOP_, HHSTOP, HDENC  */
/* Graphics accelerator         GXA_                                        */
/* Pulse width modulator        PWM_                                        */
/*          ..... TEMPEST .....                                             */
/* Transport stream switch      TSS_                                        */
/* MPEG shared RAM              MSR_                                        */
/* Bitstream processor          BSP_, VSR_, VID_                            */
/* Video controller             PVC_                                        */
/* Audio Management Processor   AMP_                                        */
/* Audio Presentation Processor APP_                                        */
/* Transport stream processor   TSP_                                        */
/* Smart card                   SMC_                                        */
/* DMA Controller               DMA_                                        */
/* RF Modulator                 TVM_                                        */
/* SATA Hard drive controller   SAT_                                        */
/* Crypto Engine                CRY_                                        */
/****************************************************************************/

/**********************************************/
/* Chip and chip rev detection identification */
/**********************************************/
/* Check for Linux Build */
#if ENABLE_LINUX_KERNEL_CODE
   #define ISTRINITY      (1)
   #define ISTRINITYREVA  (0)
   #define ISTRINITYREVB  (1)
   #define ISTRINITYREVB1 (0)

#else /* #if !ENABLE_LINUX_KERNEL_CODE */
#if CHIP_REV==AUTOSENSE
   #error "CHIP_REV==AUTOSENSE not supported at this time"
#else
   extern unsigned long ChipID;
   extern unsigned long ChipRevID;
   #define ISTRINITY      (1)
   #define ISTRINITYREVA  (CHIP_REV==REV_A_TRINITY)
   #define ISTRINITYREVB  (CHIP_REV==REV_B_TRINITY)
   /* 
    * Note, ISTRINITYREVB1 and beyond will be defined correctly at run time as it uses run time
    * variable ChipRevID which is set by startup module.
    */
   #define ISTRINITYREVB1 (((ISTRINITYREVB)&&(ChipRevID==REV_B1_TRINITY))?1:0)
   #define ISTRINITYREVB2 (((ISTRINITYREVB)&&(ChipRevID==REV_B2_TRINITY))?1:0)
   #define ISTRINTIYREVC  ((ChipRevID==REV_C_TRINITY)?1:0)

   #define IS_AT_LEAST_TRINITYB  ((ChipRevID > REV_A_TRINITY)?1:0)
   #define IS_AT_LEAST_TRINITYB1 ((ChipRevID > REV_B_TRINITY)?1:0)
   #define IS_AT_LEAST_TRINITYB2 (((ChipRevID > REV_B1_TRINITY)||(ChipRevID == REV_B2_TRINITY))?1:0)
   #define IS_AT_LEAST_TRINITYC  ((ChipRevID >= REV_C_TRINITY)?1:0)
#endif
#endif /* #if ENABLE_LINUX_KERNEL_CODE */

/**************************/
/* Chip Features and Bugs */
/**************************/
#if (CHIP_REV == REV_A_TRINITY)
#define DMX_HAS_TSP_DMA_RACE_CONDITION_BUG  YES
#define DRM_HAS_VIDEO_DISABLE_BUG           YES
#define DRM_HAS_COEFF_CORRUPTION_BUG        YES
#define DRM_HAS_WIPE_ODD_LINE_BUG           YES
#define DRM_HAS_VIDEO_START_ON_ODD_LINE_BUG YES
#define DRM_HAS_OSD_XSTART_ON_ODD_BUG       YES
#define HAS_POSTPROCESSOR                   NO
/*
 * DRMS_REQUIRE_SAME_PLL indicates there is a hardware bug that requires that
 * pixel clocks for both DRMs must be generated from the same PLL in order to
 * avoid filter coefficient corruption.  This bug also implies that only one PCR
 * PID may be used for clock recovery in the system.
 */
#define DRMS_REQUIRE_SAME_PLL
/*
 * VIDEO_UCODE_UPDATES_DRM indicates that certain registers in the DRM must be
 * updated on a field-by-field basis by the video microcode.
 */
#define VIDEO_UCODE_UPDATES_DRM

#else
/* revB and beyond */
#define DMX_HAS_TSP_DMA_RACE_CONDITION_BUG  YES
#define DRM_HAS_VIDEO_DISABLE_BUG           NO
#define DRM_HAS_COEFF_CORRUPTION_BUG        NO
#define DRM_HAS_WIPE_ODD_LINE_BUG           NO
#define DRM_HAS_VIDEO_START_ON_ODD_LINE_BUG NO
#define DRM_HAS_OSD_XSTART_ON_ODD_BUG       NO
#define HAS_POSTPROCESSOR                   YES
#endif

/* 
 * Trinity B0 has random line bug in DRM video, 
 * it is fixed for Trinity B1 and beyond.
 */
#define DRM_HAS_RANDOM_LINE_BUG  (ISTRINITYREVB && (!ISTRINITYREVB1))

/*
 * MC_REQUIRES_LOW_JITTER_PLL indicates that the memory controller requires its
 * clock source to be a low-jitter PLL (MPG0 or MPG1) in order to prevent SDRAM
 * data "dropouts" or other unwanted change.
 */
#define MC_REQUIRES_LOW_JITTER_PLL


/***********************************/
/* General Defines used everywhere */
/***********************************/
#define ROM_START_ADDRESS 0xF0000000

/*********************************/
/* General Types used everywhere */
/*********************************/
#ifndef __ASSEMBLY__
#if ENABLE_LINUX_KERNEL_CODE
   typedef unsigned long HW_DWORD;
   typedef unsigned short HW_WORD;
   typedef unsigned char HW_BYTE;
#endif /* #if ENABLE_LINUX_KERNEL_CODE */
typedef volatile HW_DWORD *LPREG;

typedef struct
{
   LPREG  pWrite;
   LPREG  pRead;
   LPREG  pStart;
   LPREG  pEnd;
} TEMPEST_BUF_DESC;                   
#endif /* __ASSEMBLY__ */

/*************/
/* Addresses */
/*************/
/* Note: On Trinity/Angelina, the cacheability of the the second view 
   of RAM at NCR_BASE is controlled by the MMU rather than the memory
   controller unlike Brazos and earlier chips. If an uncached view of
   RAM is required, software must set up the MMU accordingly to achieve
   this. */
#define NCR_BASE            0x40000000 
#define ROM_BASE            0xF0000000 
#define ROM_BASE_REGION         6

/***********************/
/* Trinity Peripherals */
/***********************/

#define HSX_BASE                0xE0000000
#define ASX_BASE                0xE0400000
#define ASX0_BASE               0xE0400000
#define ASX1_BASE               0xE0500000
#define ASX2_BASE               0xE0600000
/* MFB: Needed to change to avoid namespace conflict... */
#define PCI_IO_BASE_ADDR        0xE1000000

/*
 * HSX_BASE + 0         HSX control
 * HSX_BASE + 0x10000   IO/PCI/ATA control
 * HSX_BASE + 0x20000   DMA control
 * HSX_BASE + 0x30000   encryption engine
 * HSX_BASE + 0x40000   high speed uart(s)
 *
 * ASX0_BASE + 0        System controller
 * ASX0_BASE + 0x10000  UARTs
 * ASX0_BASE + 0x20000  smartcard
 * ASX0_BASE + 0x30000  timers
 * ASX0_BASE + 0x40000  system regs/fuses
 * ASX0_BASE + 0x50000  interrupt controller
 * ASX0_BASE + 0x60000  IR
 * ASX0_BASE + 0x70000  GPIO
 * ASX0_BASE + 0x80000  PWM
 * ASX0_BASE + 0x90000  sync serial
 * ASX0_BASE + 0xA0000  pulse timer
 * ASX0_BASE + 0xC0000  DAA
 * ASX0_BASE + 0xE0000  I2C controllers
 *
 * ASX1_BASE + 0        memory controller
 * ASX1_BASE + 0x10000  Elvis
 * ASX1_BASE + 0x30000  USB2 controller
 * ASX1_BASE + 0x50000  deinterlacer
 * ASX1_BASE + 0x60000  DRM0
 * ASX1_BASE + 0x70000  DRM1
 * ASX1_BASE + 0xD0000  encoder control
 * ASX1_BASE + 0xE0000  ASX extenstions (demod, remod, ecoders)
 *
 * ASX2_BASE + 0x0      GXA
 */

/*************************/
/* HSX Control Registers */
/*************************/
#if !(CHIP_REV == REV_A_TRINITY)

#define HSX_0_ARBMODE_REG                    (HSX_BASE + 0x0000)
#define HSX_0_ARBMODE1_REG                   (HSX_BASE + 0x0004)
#define HSX_1_ARBMODE_REG                    (HSX_BASE + 0x0010)
#define HSX_1_ARBMODE1_REG                   (HSX_BASE + 0x0014)
#define HSX_2_ARBMODE_REG                    (HSX_BASE + 0x0020)
#define HSX_2_ARBMODE1_REG                   (HSX_BASE + 0x0024)
#define HSX_3_ARBMODE_REG                    (HSX_BASE + 0x0030)
#define HSX_3_ARBMODE1_REG                   (HSX_BASE + 0x0034)

#define HSX_ARBMODE_REG(x)                ((HSX_0_ARBMODE_REG) + (x)*0x10)
#define     HSX_ARBMODE_HIGH_PRIO_MASK                0xffff0000
#define     HSX_ARBMODE_HIGH_PRIO_SHIFT                    16
#define     HSX_ARBMODE_MEDIUM_PRIO_MASK              0x0000ffff
#define     HSX_ARBMODE_MEDIUM_PRIO_SHIFT                   0

#define HSX_ARBMODE1_REG(x)               ((HSX_0_ARBMODE1_REG) + (x)*0x10)
#define     HSX_ARBMODE1_RETRY_ARB_MASK_MASK          0x00000001
#define     HSX_ARBMODE1_RETRY_ARB_MASK_SHIFT               0

#define HSX_0_BRIDGE_CTRL_REG                (HSX_BASE + 0x0040)

#define HSX_ASX_BRIDGE_CTRL_REG              (HSX_BASE + 0x0050)

#endif /* #if !(CHIP_REV == REV_A_TRINITY) */

#define HSX_PIT_GENERAL_REG                        (HSX_BASE + 0x100)
#define     HSX_PIT_GEN_CLOCK_MASK                       0x00000001
#define     HSX_PIT_GEN_CLOCK_SHIFT                             0
#define         HSX_PIT_GEN_CLOCK_ASYNC                   (0UL<<0)
#define         HSX_PIT_GEN_CLOCK_SYNC                    (1UL<<0)
#define     HSX_PIT_GEN_ASTB_MASK                        0x00000002
#define     HSX_PIT_GEN_ASTB_SHIFT                              1
#define         HSX_PIT_GEN_ASTB_DISABLE                  (0UL<<1)
#define         HSX_PIT_GEN_ASTB_ENABLE                   (1UL<<1)
#define HSX_PIT_DATA_REG                           (HSX_BASE + 0x104)
#define     HSX_PIT_DATA_BURST_WHEN_INDIC_MASK           0x00000001
#define     HSX_PIT_DATA_BURST_WHEN_INDIC_SHIFT                 0
#define         HSX_PIT_DATA_BURST_WHEN_INDIC_DISABLED    (0UL<<0)
#define         HSX_PIT_DATA_BURST_WHEN_INDIC_ENABLED     (1UL<<0)
#define     HSX_PIT_DATA_MEM_BURST_MASK                  0x00000002
#define     HSX_PIT_DATA_MEM_BURST_SHIFT                        1
#define         HSX_PIT_DATA_MEM_BURST_DISABLED           (0UL<<1)
#define         HSX_PIT_DATA_MEM_BURST_ENABLED            (1UL<<1)
#define     HSX_PIT_DATA_LOCAL_READ_CACHE_MASK           0x00000004
#define     HSX_PIT_DATA_LOCAL_READ_CACHE_SHIFT                 2
#define         HSX_PIT_DATA_LOCAL_READ_CACHE_DISABLE     (0UL<<2)
#define         HSX_PIT_DATA_LOCAL_READ_CACHE_ENABLE      (1UL<<2)
#define     HSX_PIT_DATA_WRITE_GATHER_MASK               0x00000008
#define     HSX_PIT_DATA_WRITE_GATHER_SHIFT                     3
#define         HSX_PIT_DATA_WRITE_GATHER_DISABLE         (0UL<<3)
#define         HSX_PIT_DATA_WRITE_GATHER_ENABLE          (1UL<<3)
#define     HSX_PIT_DATA_READ_REORDER_MASK               0x00000010
#define     HSX_PIT_DATA_READ_REORDER_SHFIT                     4
#define         HSX_PIT_DATA_READ_REORDER_DISABLE         (0UL<<4)
#define         HSX_PIT_DATA_READ_REORDER_ENABLE          (1UL<<4)
#define HSX_PIT_INSTR_REG                          (HSX_BASE + 0x108)
#define     HSX_PIT_INSTR_BUFFER_MASK                    0x00000001
#define     HSX_PIT_INSTR_BUFFER_SHIFT                          0
#define         HSX_PIT_INSTR_BUFFER_DISABLE              (0UL<<0)
#define         HSX_PIT_INSTR_BUFFER_ENABLE               (1UL<<0)
#define     HSX_PIT_INSTR_BUFFER_NONCACHE_MASK           0x00000002
#define     HSX_PIT_INSTR_BUFFER_NONCACHE_SHIFT                 1
#define         HSX_PIT_INSTR_BUFFER_NONCACHE_DISABLE     (0UL<<1)
#define         HSX_PIT_INSTR_BUFFER_NONCACHE_ENABLE      (1UL<<1)
#define     HSX_PIT_INSTR_CONCUR_MEMXFER_MASK            0x00000004
#define     HSX_PIT_INSTR_CONCUR_MEMXFER_SHIFT                  2
#define         HSX_PIT_INSTR_CONCUR_MEMXFER_DISABLE      (0UL<<2)
#define         HSX_PIT_INSTR_CONCUR_MEMXFER_ENABLE       (1UL<<2)
#define     HSX_PIT_INSTR_AUTO_POSTLOAD_MASK             0x00000008
#define     HSX_PIT_INSTR_AUTO_POSTLOAD_SHIFT                   3
#define         HSX_PIT_INSTR_AUTO_POSTLOAD_DISABLE       (0UL<<3)
#define         HSX_PIT_INSTR_AUTO_POSTLOAD_ENABLE        (1UL<<3)
#define     HSX_PIT_INSTR_PGTBL_PARLEL_FETCH_MASK        0x00000010
#define     HSX_PIT_INSTR_PGTBL_PARLEL_FETCH_SHIFT              4
#define         HSX_PIT_INSTR_PGTBL_PARLEL_FETCH_DISABLE  (0UL<<4)
#define         HSX_PIT_INSTR_PGTBL_PARLEL_FETCH_ENABLE   (1UL<<4)
#define     HSX_PIT_INSTR_PARSER_BUF_MASK                0x00002000
#define     HSX_PIT_INSTR_PARSER_BUF_SHIFT                     13
#define         HSX_PIT_INSTR_PARSER_BUF_DISABLE         (0UL<<13)
#define         HSX_PIT_INSTR_PARSER_BUF_ENABLE          (1UL<<13)
#define     HSX_PIT_INSTR_ROM_BUF_MASK                   0x00004000
#define     HSX_PIT_INSTR_ROM_BUF_SHIFT                        14
#define         HSX_PIT_INSTR_ROM_BUF_DISABLE            (0UL<<14)
#define         HSX_PIT_INSTR_ROM_BUF_ENABLE             (1UL<<14)
#define     HSX_PIT_INSTR_MEM_BUF_MASK                   0x00008000
#define     HSX_PIT_INSTR_MEM_BUF_SHIFT                        15
#define         HSX_PIT_INSTR_MEM_BUF_DISABLE            (0UL<<15)
#define         HSX_PIT_INSTR_MEM_BUF_ENABLE             (1UL<<15)
#define     HSX_PIT_INSTR_AUTO_BUF_REFETCH_MASK          0x00010000
#define     HSX_PIT_INSTR_AUTO_BUF_REFETCH_SHIFT               16
#define         HSX_PIT_INSTR_AUTO_BUF_REFETCH_DISABLE   (0UL<<16)
#define         HSX_PIT_INSTR_AUTO_BUF_REFETCH_ENABLE    (1UL<<16)
#define     HSX_PIT_INSTR_PREFETCH_INDICATOR_MASK        0x00020000
#define     HSX_PIT_INSTR_PREFETCH_INDICATOR_SHIFT             17
#define         HSX_PIT_INSTR_PREFETCH_INDICATOR_DISABLE (0UL<<17)
#define         HSX_PIT_INSTR_PREFETCH_INDICATOR_ENABLE  (1UL<<17)
#define     HSX_PIT_INSTR_AUTO_BUF_REFETCH_TRIG_MASK     0x00F00000
#define     HSX_PIT_INSTR_AUTO_BUF_REFETCH_TRIG_SHIFT          20

#if !(CHIP_REV == REV_A_TRINITY)

#define HSX_PREFETCH_MONITOR_REG             (HSX_BASE + 0x0120)

#define HSX_MEMORY_TIMER_REG                 (HSX_BASE + 0x0120)

#define HSX_IO_BUS_TIMER_REG                 (HSX_BASE + 0x0120)

#endif /* #if !(CHIP_REV == REV_A_TRINITY) */


#define PAGETBL_REGION_SIZE 0x08
#define NUM_PAGETBL_REGIONS   8

#define PAGETBL_REGION0_FILTER_REG                (HSX_BASE + 0x200)
#define PAGETBL_REGION0_REMAP_REG                 (HSX_BASE + 0x204)
#define PAGETBL_REGION1_FILTER_REG                (HSX_BASE + 0x208) 
#define PAGETBL_REGION1_REMAP_REG                 (HSX_BASE + 0x20C)
#define PAGETBL_REGION2_FILTER_REG                (HSX_BASE + 0x210) 
#define PAGETBL_REGION2_REMAP_REG                 (HSX_BASE + 0x214)
#define PAGETBL_REGION3_FILTER_REG                (HSX_BASE + 0x218) 
#define PAGETBL_REGION3_REMAP_REG                 (HSX_BASE + 0x21C)
#define PAGETBL_REGION4_FILTER_REG                (HSX_BASE + 0x220) 
#define PAGETBL_REGION4_REMAP_REG                 (HSX_BASE + 0x224)
#define PAGETBL_REGION5_FILTER_REG                (HSX_BASE + 0x228) 
#define PAGETBL_REGION5_REMAP_REG                 (HSX_BASE + 0x22C)
#define PAGETBL_REGION6_FILTER_REG                (HSX_BASE + 0x230) 
#define PAGETBL_REGION6_REMAP_REG                 (HSX_BASE + 0x234)
#define PAGETBL_REGION7_FILTER_REG                (HSX_BASE + 0x238) 
#define PAGETBL_REGION7_REMAP_REG                 (HSX_BASE + 0x23C)
#define     PAGETBL_REGION_FILTER_BUFFERABLE_MASK         0x00000001
#define     PAGETBL_REGION_FILTER_BUFFERABLE_SHIFT               0
#define         PAGETBL_REGION_FILTER_BUFFERABLE            (1UL<<0)
#define     PAGETBL_REGION_FILTER_CACHEABLE_MASK          0x00000002
#define     PAGETBL_REGION_FILTER_CACHEABLE_SHIFT                1
#define         PAGETBL_REGION_FILTER_CACHEABLE             (1UL<<1)
#define     PAGETBL_REGION_FILTER_PERMISSIONS_MASK        0x0000000C
#define     PAGETBL_REGION_FILTER_PERMISSIONS_SHIFT              2
#define         PAGETBL_REGION_FILTER_PERMISSIONS_NONE      (0UL<<2)
#define         PAGETBL_REGION_FILTER_PERMISSIONS_XXX1      (1UL<<2)
#define         PAGETBL_REGION_FILTER_PERMISSIONS_XXX2      (2UL<<2)
#define         PAGETBL_REGION_FILTER_PERMISSIONS_ALL       (3UL<<2)
#define     PAGETBL_REGION_FILTER_SIZE_MASK               0x0000FFF0
#define     PAGETBL_REGION_FILTER_SIZE_SHIFT                     4
#define     PAGETBL_REGION_FILTER_DOMAIN_MASK             0x000F0000
#define     PAGETBL_REGION_FILTER_DOMAIN_SHIFT                   16
#define     PAGETBL_REGION_FILTER_ADDRESS_MASK            0xFFF00000
#define     PAGETBL_REGION_FILTER_ADDRESS_SHIFT                  20
#define PAGETBL_BASE                            (HSX_BASE + 0x8000)

#define PAGETBL_REGION_SIZE_1M                         (0x0000FFF0)
#define PAGETBL_REGION_SIZE_2M                         (0x0000FFE0)
#define PAGETBL_REGION_SIZE_4M                         (0x0000FFC0)
#define PAGETBL_REGION_SIZE_8M                         (0x0000FF80)
#define PAGETBL_REGION_SIZE_16M                        (0x0000FF00)
#define PAGETBL_REGION_SIZE_32M                        (0x0000FE00)
#define PAGETBL_REGION_SIZE_64M                        (0x0000FC00)
#define PAGETBL_REGION_SIZE_128M                       (0x0000F800)
#define PAGETBL_REGION_SIZE_256M                       (0x0000F000)
#define PAGETBL_REGION_SIZE_512M                       (0x0000E000)
#define PAGETBL_REGION_SIZE_1024M                      (0x0000C000)
#define PAGETBL_REGION_SIZE_2048M                      (0x00008000)

#define PAGETBL_REGION_FILTER_REG(x)   (PAGETBL_REGION0_FILTER_REG + (x)*PAGETBL_REGION_SIZE)
#define PAGETBL_REGION_REMAP_REG(x)    (PAGETBL_REGION0_REMAP_REG  + (x)*PAGETBL_REGION_SIZE)


/*******/
/* PCI */
/*******/
#define PCI_BASE        (HSX_BASE + 0x10000)

#define ISA_BANK_SIZE 0x100000

#define PCI_DESC_BASE                                          (PCI_BASE + 0x00)
#define PCI_ROM_DESC_BASE                                      (PCI_BASE + 0x00)
#define PCI_ROM_DESC0_REG                                      (PCI_BASE + 0x00)
#define PCI_ROM_DESC1_REG                                      (PCI_BASE + 0x04)
#define     PCI_ROM_DESC_HOLD_TIME_MASK                            0x00000003
#define     PCI_ROM_DESC_HOLD_TIME_SHIFT                                  0
#define     PCI_ROM_DESC_SETUP_TIME_MASK                           0x0000000C
#define     PCI_ROM_DESC_SETUP_TIME_SHIFT                                 2
#define     PCI_ROM_DESC_WIDTH_MASK                                0x00000030
#define     PCI_ROM_DESC_WIDTH_SHIFT                                      4
#define         PCI_ROM_DESC_WIDTH_32                                (0UL<<4)
#define         PCI_ROM_DESC_WIDTH_8                                 (1UL<<4)
#define         PCI_ROM_DESC_WIDTH_16                                (2UL<<4)
#define     PCI_ROM_DESC_CS_MASK                                   0x00000700
#define     PCI_ROM_DESC_CS_SHIFT                                         8
#define     PCI_ROM_DESC_BURST_ENABLE_MASK                         0x00000800
#define     PCI_ROM_DESC_BURST_ENABLE_SHIFT                              11
#define         PCI_ROM_DESC_BURST_DISABLE                          (0UL<<11)
#define         PCI_ROM_DESC_BURST_ENABLE                           (1UL<<11)
#define     PCI_ROM_DESC_BURST_WAIT_MASK                           0x0000F000
#define     PCI_ROM_DESC_BURST_WAIT_SHIFT                                12
#define     PCI_ROM_DESC_READ_WAIT_MASK                            0x007F0000
#define     PCI_ROM_DESC_READ_WAIT_SHIFT                                 16
#define     PCI_ROM_DESC_FLASH_PROGRAM_MASK                        0x00800000
#define     PCI_ROM_DESC_FLASH_PROGRAM_SHIFT                             23
#define         PCI_ROM_DESC_FLASH_NORMAL_MODE                      (0UL<<23)
#define         PCI_ROM_DESC_FLASH_PROGRAM_MODE                     (1UL<<23)
#define     PCI_ROM_DESC_WRITE_WAIT_MASK                           0x7F000000
#define     PCI_ROM_DESC_WRITE_WAIT_SHIFT                                24
#define     PCI_ROM_DESC_TYPE_MASK                                 0x80000000
#define     PCI_ROM_DESC_TYPE_SHIFT                                      31
#define         PCI_ROM_DESC_TYPE_ROM                               (0UL<<31)
#define         PCI_ROM_DESC_TYPE_ISA                               (1UL<<31)

#define PCI_ISA_DESC_BASE                                      (PCI_BASE + 0x00)
#define PCI_ISAROM_DESC2_REG                                   (PCI_BASE + 0x08)
#define PCI_ISAROM_DESC3_REG                                   (PCI_BASE + 0x0C)
#define PCI_ISA_DESC4_REG                                      (PCI_BASE + 0x10)
#define PCI_ISA_DESC5_REG                                      (PCI_BASE + 0x14)
#define PCI_ISA_DESC6_REG                                      (PCI_BASE + 0x18)
#define PCI_ISA_DESC7_REG                                      (PCI_BASE + 0x1C)
#define     PCI_ISA_DESC_WIDTH_MASK                                0x00000030
#define     PCI_ISA_DESC_WIDTH_SHIFT                                      4
#define         PCI_ISA_DESC_WIDTH_8BIT                            0x00000010
#define         PCI_ISA_DESC_WIDTH_16BIT                           0x00000020
#define     PCI_ISA_DESC_INCR_MASK                                 0x00000800
#define     PCI_ISA_DESC_INCR_SHIFT                                      11
#define     PCI_ISA_DESC_HOLD_TIME_MASK                            0x00000003
#define     PCI_ISA_DESC_HOLD_TIME_SHIFT                                  0
#define     PCI_ISA_DESC_SETUP_TIME_MASK                           0x0000000C
#define     PCI_ISA_DESC_SETUP_TIME_SHIFT                                 2
#define     PCI_ISA_DESC_SYNC_IO_ENABLE_MASK                       0x00000010
#define     PCI_ISA_DESC_SYNC_IO_ENABLE_SHIFT                             4
#define         PCI_ISA_DESC_SYNC_IO_DISABLE                         (0UL<<4)
#define         PCI_ISA_DESC_SYNC_IO_ENABLE                          (1UL<<4)
#define     PCI_ISA_DESC_REG_PROG_MASK                             0x00000020
#define     PCI_ISA_DESC_REG_PROG_SHIFT                                   5
#define         PCI_ISA_DESC_REG_IS_PROG                             (1UL<<5)
#define     PCI_ISA_DESC_IO_TYPE_MASK                              0x00000040
#define     PCI_ISA_DESC_IO_TYPE_SHIFT                                    6
#define         PCI_ISA_DESC_IO_TYPE_OE_WE                           (0UL<<6)
#define         PCI_ISA_DESC_IO_TYPE_IORD_IOWR                       (1UL<<6)
#define         PCI_IS_IO                                            (1UL<<6)
#define     PCI_ISA_DESC_REG_ASSERT_ENABLE_MASK                    0x00000080
#define     PCI_ISA_DESC_REG_ASSERT_ENABLE_SHIFT                          7
#define         PCI_ISA_DESC_REG_ASSERT_DISABLE                      (0UL<<7)
#define         PCI_ISA_DESC_REG_ASSERT_ENABLE                       (1UL<<7)
#define         PCI_NEEDS_ISA_REG                                    (1UL<<7)
#define     PCI_ISA_DESC_CS_MASK                                   0x00000700
#define     PCI_ISA_DESC_CS_SHIFT                                         8
#define     PCI_ISA_DESC_EXT_WAIT_MASK                             0x00003000
#define     PCI_ISA_DESC_EXT_WAIT_SHIFT                                  12
#define         PCI_ISA_DESC_NO_EXT_WAIT_STATES                     (0UL<<12)
#define         PCI_ISA_DESC_ISA_RDY_WAIT_IS_0                      (2UL<<12)
#define         PCI_ISA_DESC_ISA_RDY_WAIT_IS_1                      (3UL<<12)
#define     PCI_ISA_DESC_READ_WAIT_MASK                            0x007F0000
#define     PCI_ISA_DESC_READ_WAIT_SHIFT                                 16
#define     PCI_ISA_DESC_WRITE_WAIT_MASK                           0x7F000000
#define     PCI_ISA_DESC_WRITE_WAIT_SHIFT                                24
#define     PCI_ISA_DESC_TYPE_MASK                                 0x80000000
#define     PCI_ISA_DESC_TYPE_SHIFT                                      31
#define         PCI_ISA_DESC_TYPE_ROM                               (0UL<<31)
#define         PCI_ISA_DESC_TYPE_ISA                               (1UL<<31)
#define         PCI_IS_ISA                                          (1UL<<31)

#define PCI_ROM_MAP_BASE                                       (PCI_BASE + 0x20)
#define PCI_ROM0_MAP_REG                                       (PCI_BASE + 0x20)
#define PCI_ROM1_MAP_REG                                       (PCI_BASE + 0x24)
#define PCI_ROM2_MAP_REG                                       (PCI_BASE + 0x28)
#define PCI_ROM3_MAP_REG                                       (PCI_BASE + 0x2C)
#define     PCI_ROM_MAP_SIZE_MASK                                  0x00000FFF
#define     PCI_ROM_MAP_SIZE_SHIFT                                        0
#define     PCI_ROM_MAP_OFFSET_MASK                                0x0FFF0000
#define     PCI_ROM_MAP_OFFSET_SHIFT                                     16

#define PCI_ROM_MODE_REG                                       (PCI_BASE + 0x30)
#define     PCI_ROM_GLOBAL_FLASH_PROGRAM_MASK                      0x00000001
#define     PCI_ROM_GLOBAL_FLASH_PROGRAM_SHIFT                            0
#define         PCI_ROM_GLOBAL_FLASH_NORMAL_MODE                     (0UL<<0)
#define         PCI_ROM_GLOBAL_FLASH_PROGRAM_MODE                    (1UL<<0)
#define     PCI_ROM_PREFETCH_ENABLE_MASK                           0x00000002
#define     PCI_ROM_PREFETCH_ENABLE_SHIFT                                 1
#define         PCI_ROM_PREFETCH_DISABLE                             (0UL<<1)
#define         PCI_ROM_PREFETCH_ENABLE                              (1UL<<1)
#define     PCI_ROM_SYNC_BURST_FLASH_ENABLE_MASK                   0x00000010
#define     PCI_ROM_SYNC_BURST_FLASH_ENABLE_SHIFT                         4
#define         PCI_ROM_SYNC_BURST_FLASH_DISABLE                     (0UL<<4)
#define         PCI_ROM_SYNC_BURST_FLASH_ENABLE                      (1UL<<4)
#define     PCI_ROM_SYNC_FLASH_CTRL_ENABLE_MASK                    0x00000020
#define     PCI_ROM_SYNC_FLASH_CTRL_ENABLE_SHIFT                          5
#define         PCI_ROM_SYNC_FLASH_CTRL_DISABLE                      (0UL<<5)
#define         PCI_ROM_SYNC_FLASH_CTRL_ENABLE                       (1UL<<5)
#define     PCI_ROM_SYNC_IO_CLOCK_DIVIDER_MASK                     0x00000F00
#define     PCI_ROM_SYNC_IO_CLOCK_DIVIDER_SHIFT                           8
#define     PCI_ROM_SYNC_IO_CLOCK_DIVIDER_ASYNC                      (0UL<<8)
/* the following are for Rev B */
#define     PCI_ROM_REQ0_SYNC_SHIFT                                      12
#define     PCI_ROM_REQ1_SYNC_SHIFT                                      14
#define     PCI_ROM_REQ2_SYNC_SHIFT                                      16

#define PCI_ROM_XOE_MASK_REG                                   (PCI_BASE + 0x34)
#define     PCI_ROM_XOE_CS_MASK                                    0x0000003F
#define     PCI_ROM_XOE_CS_SHIFT                                          0

#define PCI_PAGE_BOUNDARY_REG                                  (PCI_BASE + 0x38)
#define     PCI_PAGE_BOUNDARY_PAGE_SIZE_MASK                       0x000000FF
#define     PCI_PAGE_BOUNDARY_PAGE_SIZE_SHIFT                             0

#define PCI_IO_TIMEOUT_REG                                     (PCI_BASE + 0x3C)

#define PCI_CFG_ADDR_REG                                       (PCI_BASE + 0x40)
#define     PCI_CFG_ADDR_REGISTER_MASK                             0x000000FC
#define     PCI_CFG_ADDR_REGISTER_SHIFT                                   2
#define     PCI_CFG_ADDR_FUNCTION_MASK                             0x00000700
#define     PCI_CFG_ADDR_FUNCTION_SHIFT                                   8
#define     PCI_CFG_ADDR_DEVICE_MASK                               0x0000F800
#define     PCI_CFG_ADDR_DEVICE_SHIFT                                    11
#define     PCI_CFG_ADDR_BUS_MASK                                  0x00FF0000
#define     PCI_CFG_ADDR_BUS_SHIFT                                       16
#define     PCI_CFG_ADDR_ENABLE_BIT_MASK                           0x80000000
#define     PCI_CFG_ADDR_ENABLE_BIT_SHIFT                                31
#define         PCI_CFG_ADDR_ENABLE_BIT_DISABLE                     (0UL<<31)
#define         PCI_CFG_ADDR_ENABLE_BIT_ENABLE                      (1UL<<31)

#define PCI_CFG_DATA_REG                                       (PCI_BASE + 0x44)

#define PCI_RESET_REG                                          (PCI_BASE + 0x48)
#define     PCI_RESET_MASK                                         0x00000001
#define     PCI_RESET_SHIFT                                               0
#define         PCI_RESET_DEASSERTED                                 (0UL<<0)
#define         PCI_RESET_ASSERTED                                   (1UL<<0)
#define     PCI_RESET_IN_MASK                                      0x00000002
#define     PCI_RESET_IN_SHIFT                                            1
#define         PCI_RESET_IN_ASSERTED                                (0UL<<1)
#define         PCI_RESET_IN_DEASSERTED                              (1UL<<1)

#define PCI_EXTINT_REG                                         (PCI_BASE + 0x4C)
#define     PCI_EXTINT_INTA_ENABLE_MASK                            0x00000001
#define     PCI_EXTINT_INTA_ENABLE_SHIFT                                  0
#define         PCI_EXTINT_INTA_ENABLE_DEASSERTED                    (0UL<<0)
#define         PCI_EXTINT_INTA_ENABLE_ASSERTED                      (1UL<<0)
#define     PCI_EXTINT_INTA_STATUS_MASK                            0x00000002
#define     PCI_EXTINT_INTA_STATUS_SHIFT                                  1
#define         PCI_EXTINT_INTA_STATUS_ASSERTED                      (0UL<<1)
#define         PCI_EXTINT_INTA_STATUS_DEASSERTED                    (1UL<<1)

#define PCI_INTR_ENABLE_REG                                    (PCI_BASE + 0x50)
#define PCI_INTR_STATUS_REG                                    (PCI_BASE + 0x54)
#define     PCI_INTR_INTA_ENABLE_MASK                              0x00000001
#define     PCI_INTR_INTA_ENABLE_SHIFT                                    0
#define         PCI_INTR_INTA_ENABLE                                 (1UL<<0)
#define     PCI_INTR_RESET_ASSERTED_MASK                           0x00000002
#define     PCI_INTR_RESET_ASSERTED_SHIFT                                 1
#define         PCI_INTR_RESET_ASSERTED                              (1UL<<1)
#define     PCI_INTR_RESET_DEASSERTED_MASK                         0x00000004
#define     PCI_INTR_RESET_DEASSERTED_SHIFT                               2
#define         PCI_INTR_RESET_DEASSERTED                            (1UL<<2)
#define     PCI_INTR_MASTER_PARITY_ERROR_MASK                      0x00000400
#define     PCI_INTR_MASTER_PARITY_ERROR_SHIFT                           10
#define         PCI_INTR_MASTER_PARITY_ERROR                        (1UL<<10)
#define     PCI_INTR_SLAVE_SIGNALLED_TARGET_ABORT_MASK             0x00000800
#define     PCI_INTR_SLAVE_SIGNALLED_TARGET_ABORT_SHIFT                  11
#define         PCI_INTR_SLAVE_SIGNALLED_TARGET_ABORT               (1UL<<11)
#define     PCI_INTR_MASTER_RECEIVED_TARGET_ABORT_MASK             0x00001000
#define     PCI_INTR_MASTER_RECEIVED_TARGET_ABORT_SHIFT                  12
#define         PCI_INTR_MASTER_RECEIVED_TARGET_ABORT               (1UL<<12)
#define     PCI_INTR_MASTER_DETECTED_MASTER_ABORT_MASK             0x00002000
#define     PCI_INTR_MASTER_DETECTED_MASTER_ABORT_SHIFT                  13
#define         PCI_INTR_MASTER_DETECTED_MASTER_ABORT               (1UL<<13)
#define     PCI_INTR_SYSTEM_ERROR_MASK                             0x00004000
#define     PCI_INTR_SYSTEM_ERROR_SHIFT                                  14
#define         PCI_INTR_SYSTEM_ERROR                               (1UL<<14)
#define     PCI_INTR_PARITY_ERROR_MASK                             0x00008000
#define     PCI_INTR_PARITY_ERROR_SHIFT                                  15
#define         PCI_INTR_PARITY_ERROR                               (1UL<<15)

#define PCI_REMAP_REG                                          (PCI_BASE + 0x58)
#define     PCI_REMAP_IO_REMAP_MASK                                0x0000FFF0
#define     PCI_REMAP_IO_REMAP_SHIFT                                      4
#define     PCI_REMAP_MEM_REMAP_MASK                               0xE0000000
#define     PCI_REMAP_MEM_REMAP_SHIFT                                    29

#define PCI_DESC2_BASE                                         (PCI_BASE + 0x80)
#define PCI_ROM_DESC0_REG2                                     (PCI_BASE + 0x80)
#define PCI_ROM_DESC1_REG2                                     (PCI_BASE + 0x84)
#define PCI_ISAROM_DESC2_REG2                                  (PCI_BASE + 0x88)
#define PCI_ISAROM_DESC3_REG2                                  (PCI_BASE + 0x8C)
#define PCI_ISA_DESC4_REG2                                     (PCI_BASE + 0x90)
#define PCI_ISA_DESC5_REG2                                     (PCI_BASE + 0x94)
#define PCI_ISA_DESC6_REG2                                     (PCI_BASE + 0x98)
#define PCI_ISA_DESC7_REG2                                     (PCI_BASE + 0x9C)
#define     PCI_DESC2_ADDR_HOLD_TIME_MASK                          0x0000001F
#define     PCI_DESC2_ADDR_HOLD_TIME_SHIFT                                0
#define     PCI_DESC2_CTRL_SETUP_TIME_MASK                         0x00000FE0
#define     PCI_DESC2_CTRL_SETUP_TIME_SHIFT                               5
#define     PCI_DESC2_CS_HOLD_TIME_MASK                            0x0001F000
#define     PCI_DESC2_CS_HOLD_TIME_SHIFT                                 12
#define     PCI_DESC2_CS_SETUP_TIME_MASK                           0x00FE0000
#define     PCI_DESC2_CS_SETUP_TIME_SHIFT                                17
#define     PCI_DESC2_REG_ACCESS_TIME_MASK                         0x0F000000
#define     PCI_DESC2_REG_ACCESS_TIME_SHIFT                              24
#define     PCI_DESC2_REG_SETUP_TIME_MASK                          0xF0000000
#define     PCI_DESC2_REG_SETUP_TIME_SHIFT                               28

/* Macro allowing the address of a descriptor to be determined from the
   descriptor number. */
#define PCI_ISA_PRIMARY_DESC_ADDR(desc_num) (PCI_ISA_DESC_BASE + 4*(desc_num))
#define PCI_ISA_SECONDARY_DESC_ADDR(desc_num) (PCI_DESC2_BASE + 4*(desc_num))

/* Use this macro to determine an ISA device base address from its 
   descriptor number. */
#define PCI_ISA_DEVICE_BASE(desc_num) (PCI_IO_BASE_ADDR + ((desc_num)*ISA_BANK_SIZE))

/*
 * PCI Device Config Space Offsets (by dword)
 */

#define PCI_ID_OFF                                             0x00
#define PCI_CMD_STAT_OFF                                       0x01
#define PCI_REV_ID_CLASS_CODE_OFF                              0x02
#define PCI_CLS_LT_HT_BIST_OFF                                 0x03
#define PCI_BASE_ADDR_0_OFF                                    0x04
#define PCI_BASE_ADDR_1_OFF                                    0x05
#define PCI_BASE_ADDR_2_OFF                                    0x06
#define PCI_BASE_ADDR_3_OFF                                    0x07
#define PCI_BASE_ADDR_4_OFF                                    0x08
#define PCI_BASE_ADDR_5_OFF                                    0x09
#define PCI_SUBSYSTEM_IDS                                      0x0b
#define PCI_ROM_BASE_ADDR_OFF                                  0x0c
#define PCI_IL_IP_MING_MAXG_OFF                                0x0f
#define PCI_BASE_ENABLE_SIZE                                   0x10
#define PCI_BASE_REMAP                                         0x11
#define PCI_ENABLE_TRDY                                        0x12

/*
 * PCI Device Config Space Command Register
 */

#define     PCI_CMD_IO_ACCESS_ENABLE_MASK                          0x00000001
#define     PCI_CMD_IO_ACCESS_ENABLE_SHIFT                                0
#define         PCI_CMD_IO_ACCESS_ENABLE                             (1UL<<0)
#define     PCI_CMD_MEM_ACCESS_ENABLE_MASK                         0x00000002
#define     PCI_CMD_MEM_ACCESS_ENABLE_SHIFT                               1
#define         PCI_CMD_MEM_ACCESS_ENABLE                            (1UL<<1)
#define     PCI_CMD_MASTER_ENABLE_MASK                             0x00000004
#define     PCI_CMD_MASTER_ENABLE_SHIFT                                   2
#define         PCI_CMD_MASTER_ENABLE                                (1UL<<2)
#define     PCI_CMD_SPECIAL_CYCLE_RECOGNITION_ENABLE_MASK          0x00000008
#define     PCI_CMD_SPECIAL_CYCLE_RECOGNITION_ENABLE_SHIFT                3
#define         PCI_CMD_SPECIAL_CYCLE_RECOGNITION_ENABLE             (1UL<<3)
#define     PCI_CMD_MEM_WRITE_AND_INVALIDATE_ENABLE_MASK           0x00000010
#define     PCI_CMD_MEM_WRITE_AND_INVALIDATE_ENABLE_SHIFT                 4
#define         PCI_CMD_MEM_WRITE_AND_INVALIDATE_ENABLE              (1UL<<4)
#define     PCI_CMD_PALETTE_SNOOP_ENABLE_MASK                      0x00000020
#define     PCI_CMD_PALETTE_SNOOP_ENABLE_SHIFT                            5
#define         PCI_CMD_PALETTE_SNOOP_ENABLE                         (1UL<<5)
#define     PCI_CMD_PARITY_ERROR_RESPONSE_ENABLE_MASK              0x00000040
#define     PCI_CMD_PARITY_ERROR_RESPONSE_ENABLE_SHIFT                    6
#define         PCI_CMD_PARITY_ERROR_RESPONSE_ENABLE                 (1UL<<6)
#define     PCI_CMD_WAIT_CYCLE_ENABLE_MASK                         0x00000080
#define     PCI_CMD_WAIT_CYCLE_ENABLE_SHIFT                               7
#define         PCI_CMD_WAIT_CYCLE_ENABLE                            (1UL<<7)
#define     PCI_CMD_SYSTEM_ERROR_ENABLE_MASK                       0x00000100
#define     PCI_CMD_SYSTEM_ERROR_ENABLE_SHIFT                             8
#define         PCI_CMD_SYSTEM_ERROR_ENABLE                          (1UL<<8)
#define     PCI_CMD_FAST_BACK_TO_BACK_ENABLE_MASK                  0x00000200
#define     PCI_CMD_FAST_BACK_TO_BACK_ENABLE_SHIFT                        9
#define         PCI_CMD_FAST_BACK_TO_BACK_ENABLE                     (1UL<<9)

/*
 * PCI-PCCard/CardBus Bridge Config Space Offsets
 */

#define PCI_PCCARD_BASE_ADDR_OFF                               0x04
#define PCI_BUS_NUM_OFF                                        0x06
#define PCI_CARDBUS_MEM_BASE_0_OFF                             0x07
#define PCI_CARDBUS_MEM_LIMIT_0_OFF                            0x08
#define PCI_CARDBUS_MEM_BASE_1_OFF                             0x09
#define PCI_CARDBUS_MEM_LIMIT_1_OFF                            0x0A
#define PCI_CARDBUS_IO_BASE_0_OFF                              0x0B
#define PCI_CARDBUS_IO_LIMIT_0_OFF                             0x0C
#define PCI_CARDBUS_IO_BASE_1_OFF                              0x0D
#define PCI_CARDBUS_IO_LIMIT_1_OFF                             0x0E
#define PCI_CARDBUS_BRIDGE_CTRL_OFF                            0x0F
#define PCI_PCCARD_IO_BASE_OFF                                 0x11
#define PCI_PCCARD_SYS_CTRL_OFF                                0x20
#define PCI_PCCARD_GPIO_OFF                                    0x23
#define PCI_PCCARD_RTY_DC_CC_DR_OFF                            0x24
#define PCI_PCCARD_SKT_DMA_OFF                                 0x25
#define PCI_PCCARD_DDMA_OFF                                    0x26
#define PCI_CARDBUS_POWER_OFF                                  0x29
#define PCI_PCCARD_GPE_OFF                                     0x2a
#define PCI_PCCARD_GPIO_IO_OFF                                 0x2b

/*
 * PCI ATA Subsystem
 */

#define PCI_ATA_DMA_CTRL_REG                                  (PCI_BASE + 0x100)
#define     PCI_ATA_DMA_ENABLE_MASK                                0x00000001
#define     PCI_ATA_DMA_ENABLE_SHIFT                                      0
#define         PCI_ATA_DMA_DISABLE                                  (0UL<<0)
#define         PCI_ATA_DMA_ENABLE                                   (1UL<<0)
#define     PCI_ATA_DMA_MODE_MASK                                  0x00000002
#define     PCI_ATA_DMA_MODE_SHIFT                                        1
#define         PCI_ATA_DMA_MODE_MWDMA                               (0UL<<1)
#define         PCI_ATA_DMA_MODE_UDMA                                (1UL<<1)
#define     PCI_ATA_DMA_DIR_MASK                                   0x00000004
#define     PCI_ATA_DMA_DIR_SHIFT                                         2
#define         PCI_ATA_DMA_DIR_READ                                 (0UL<<2)
#define         PCI_ATA_DMA_DIR_WRITE                                (1UL<<2)
#define     PCI_ATA_INTR_ENABLE_MASK                               0x00000008
#define     PCI_ATA_INTR_ENABLE_SHIFT                                     3
#define         PCI_ATA_INTR_DISABLE                                 (0UL<<3)
#define         PCI_ATA_INTR_ENABLE                                  (1UL<<3)
#define     PCI_ATA_DES_ENABLE_MASK                                0x00000010
#define     PCI_ATA_DES_ENABLE_SHIFT                                      4
#define         PCI_ATA_DES_DISABLE                                  (0UL<<4)
#define         PCI_ATA_DES_ENABLE                                   (1UL<<4)
#define     PCI_ATA_DES_TYPE_MASK                                  0x00000020
#define     PCI_ATA_DES_TYPE_SHIFT                                        5
#define         PCI_ATA_DES_TYPE_ALL_DATA                            (0UL<<5)
#define         PCI_ATA_DES_TYPE_PKT_DATA                            (1UL<<5)
#define     PCI_ATA_XFER_COUNT_MASK                                0xFFFFFF00
#define     PCI_ATA_XFER_COUNT_SHIFT                                      8

#define PCI_ATA_DMA_STATUS_REG                                (PCI_BASE + 0x104)
#define     PCI_ATA_DMA_ACTIVE_MASK                                0x00000001
#define     PCI_ATA_DMA_ACTIVE_SHIFT                                      0
#define         PCI_ATA_DMA_INACTIVE                                 (0UL<<0)
#define         PCI_ATA_DMA_ACTIVE                                   (1UL<<0)
#define     PCI_ATA_DMA_COMPLETE_MASK                              0x00000002
#define     PCI_ATA_DMA_COMPLETE_SHIFT                                    1
#define         PCI_ATA_DMA_INCOMPLETE                               (0UL<<1)
#define         PCI_ATA_DMA_COMPLETE                                 (1UL<<1)
#define     PCI_ATA_PIO_ERROR_MASK                                 0x00000004
#define     PCI_ATA_PIO_ERROR_SHIFT                                       2
#define         PCI_ATA_PIO_NO_ERROR                                 (0UL<<2)
#define         PCI_ATA_PIO_ERROR                                    (1UL<<2)

#define PCI_ATA_DMA_TARGET_REG                                (PCI_BASE + 0x108)

#define PCI_ATA_DMA_MODE_REG                                  (PCI_BASE + 0x10C)
#define     PCI_ATA_DMAREQ_PINCTL_MASK                             0x00000001
#define     PCI_ATA_DMAREQ_PINCTL_SHIFT                                   0
#define         PCI_ATA_DMAREQ_PINCTL_USE_ISA                        (0UL<<0)
#define         PCI_ATA_DMAREQ_PINCTL_USE_PIO                        (1UL<<0)
#define     PCI_ATA_BREAK_MWDMA_BURSTS_AT_16_MASK                  0x00000002
#define     PCI_ATA_BREAK_MWDMA_BURSTS_AT_16_SHIFT                        1
#define         PCI_ATA_DONT_BREAK_MWDMA_BURSTS_AT_16                (0UL<<1)
#define         PCI_ATA_BREAK_MWDMA_BURSTS_AT_16                     (1UL<<1)
#define     PCI_ATA_PRESMPL_SEL_MASK                               0x0000001C
#define     PCI_ATA_PRESMPL_SEL_SHIFT                                     2
#define         PCI_ATA_PRESMPL_SEL_RAW                              (0UL<<2)
#define         PCI_ATA_PRESMPL_SEL_DSYNC0                           (1UL<<2)
#define         PCI_ATA_PRESMPL_SEL_DSYNC1                           (2UL<<2)
#define         PCI_ATA_PRESMPL_SEL_DSYNC2                           (3UL<<2)
#define         PCI_ATA_PRESMPL_SEL_DSYNC3                           (4UL<<2)
#define     PCI_ATA_ENABLE_PIO_READ_TIMEOUT_MASK                   0x00000020
#define     PCI_ATA_ENABLE_PIO_READ_TIMEOUT_SHIFT                         5
#define         PCI_ATA_DISABLE_PIO_READ_TIMEOUT                     (0UL<<5)
#define         PCI_ATA_ENABLE_PIO_READ_TIMEOUT                      (1UL<<5)
#define     PCI_ATA_DBG_SEL_MASK                                   0x000000C0
#define     PCI_ATA_DBG_SEL_SHIFT                                         6
#define     PCI_ATA_DMA_BURST_BOUNDARY_MASK                        0x0000FF00
#define     PCI_ATA_DMA_BURST_BOUNDARY_SHIFT                              8
#define     PCI_ATA_UDMA_READ_FIFO_FULL_LEVEL_MASK                 0x000F0000
#define     PCI_ATA_UDMA_READ_FIFO_FULL_LEVEL_SHIFT                      16
#define     PCI_ATA_DATA_OUT_DELAY_CTRL_MASK                       0x00300000
#define     PCI_ATA_DATA_OUT_DELAY_CTRL_SHIFT                            20
#define         PCI_ATA_DATA_OUT_DELAY_CTRL_0_0_NS                  (0UL<<20)
#define         PCI_ATA_DATA_OUT_DELAY_CTRL_2_5_NS                  (1UL<<20)
#define         PCI_ATA_DATA_OUT_DELAY_CTRL_5_0_NS                  (2UL<<20)
#define         PCI_ATA_DATA_OUT_DELAY_CTRL_7_5_NS                  (3UL<<20)
#define     PCI_ATA_DATA_IN_DELAY_CTRL_MASK                        0x00C00000
#define     PCI_ATA_DATA_IN_DELAY_CTRL_SHIFT                             22
#define         PCI_ATA_DATA_IN_DELAY_CTRL_0_0_NS                   (0UL<<22)
#define         PCI_ATA_DATA_IN_DELAY_CTRL_2_5_NS                   (1UL<<22)
#define         PCI_ATA_DATA_IN_DELAY_CTRL_5_0_NS                   (2UL<<22)
#define         PCI_ATA_DATA_IN_DELAY_CTRL_7_5_NS                   (3UL<<22)

#define PCI_ATA_MWDMA_TIMING_REG                              (PCI_BASE + 0x110)
#define     PCI_ATA_MWDMA_ACTIVE_TIME_MASK                         0x000000FF
#define     PCI_ATA_MWDMA_ACTIVE_TIME_SHIFT                               0
#define     PCI_ATA_MWDMA_WREC_TIME_MASK                           0x0000FF00
#define     PCI_ATA_MWDMA_WREC_TIME_SHIFT                                 8
#define     PCI_ATA_MWDMA_RREC_TIME_MASK                           0x00FF0000
#define     PCI_ATA_MWDMA_RREC_TIME_SHIFT                                16
#define     PCI_ATA_MWDMA_CSSETUP_TIME_MASK                        0x0F000000
#define     PCI_ATA_MWDMA_CSSETUP_TIME_SHIFT                             24
#define     PCI_ATA_MWDMA_CSHOLD_TIME_MASK                         0xF0000000
#define     PCI_ATA_MWDMA_CSHOLD_TIME_SHIFT                              28

#define PCI_ATA_UDMA_TIMING_REG                               (PCI_BASE + 0x114)
#define     PCI_ATA_UDMA_SETUP_TIME_MASK                           0x000000FF
#define     PCI_ATA_UDMA_SETUP_TIME_SHIFT                                 0
#define     PCI_ATA_UDMA_HOLD_TIME_MASK                            0x0000FF00
#define     PCI_ATA_UDMA_HOLD_TIME_SHIFT                                  8
#define     PCI_ATA_UDMA_RP_TIME_MASK                              0x00FF0000
#define     PCI_ATA_UDMA_RP_TIME_SHIFT                                   16
#define     PCI_ATA_UDMA_INIT_TIME_MASK                            0x0F000000
#define     PCI_ATA_UDMA_INIT_TIME_SHIFT                                 24
#define     PCI_ATA_UDMA_CRC_SETUP_AND_STROBE_TO_DMA_ACK_TIME_MASK 0xF0000000
#define     PCI_ATA_UDMA_CRC_SETUP_AND_STROBE_TO_DMA_ACK_TIME_SHIFT      28

#define PCI_ATA_PIO_TIMING_REG                                (PCI_BASE + 0x118)
#define     PCI_ATA_PIO_HOLD_TIME_MASK                             0x000000FF
#define     PCI_ATA_PIO_HOLD_TIME_SHIFT                                   0
#define     PCI_ATA_PIO_ACCESS_TIME_MASK                           0x0000FF00
#define     PCI_ATA_PIO_ACCESS_TIME_SHIFT                                 8
#define     PCI_ATA_PIO_SETUP_TIME_MASK                            0x00FF0000
#define     PCI_ATA_PIO_SETUP_TIME_SHIFT                                 16
#define     PCI_ATA_PIO_DELAY_TIME_MASK                            0xFF000000
#define     PCI_ATA_PIO_DELAY_TIME_SHIFT                                 24

#define PCI_ATA_CS_SELECT_REG                                 (PCI_BASE + 0x11C)
#define     PCI_ATA_DESC_MASK                                      0x000000FF
#define     PCI_ATA_DESC_SHIFT                                            0
#define         PCI_ATA_DESC0                                        (1UL<<0)
#define         PCI_ATA_DESC1                                        (1UL<<1)
#define         PCI_ATA_DESC2                                        (1UL<<2)
#define         PCI_ATA_DESC3                                        (1UL<<3)
#define         PCI_ATA_DESC4                                        (1UL<<4)
#define         PCI_ATA_DESC5                                        (1UL<<5)
#define         PCI_ATA_DESC6                                        (1UL<<6)
#define         PCI_ATA_DESC7                                        (1UL<<7)
#define     PCI_ATA_CS_MASK                                        0x0000FF00
#define     PCI_ATA_CS_SHIFT                                              8
#define         PCI_ATA_CS0                                          (1UL<<8)
#define         PCI_ATA_CS1                                          (1UL<<9)
#define         PCI_ATA_CS2                                         (1UL<<10)
#define         PCI_ATA_CS3                                         (1UL<<11)
#define         PCI_ATA_CS4                                         (1UL<<12)
#define         PCI_ATA_CS5                                         (1UL<<13)
#define         PCI_ATA_CS6                                         (1UL<<14)
#define         PCI_ATA_CS7                                         (1UL<<15)
#define PCI_ATA_DESC(desc)                                           (1<<(desc))
#define PCI_ATA_CS(cs)                             ((1UL<<(cs))<<PCI_ATA_CS_SHIFT)

#define PCI_ATA_SCRAMBLE_KEY_REG                              (PCI_BASE + 0x120)

#define PCI_ATA_INTR_ENABLE_REG                               (PCI_BASE + 0x124)
#define     PCI_ATA_DMA_COMPLETE_INTR_ENABLE_MASK                  0x00000002
#define     PCI_ATA_DMA_COMPLETE_INTR_ENABLE_SHIFT                        1
#define         PCI_ATA_DMA_COMPLETE_INTR_DISABLE                    (0UL<<1)
#define         PCI_ATA_DMA_COMPLETE_INTR_ENABLE                     (1UL<<1)
#define     PCI_ATA_PIO_ERROR_INTR_ENABLE_MASK                     0x00000004
#define     PCI_ATA_PIO_ERROR_INTR_ENABLE_SHIFT                           2
#define         PCI_ATA_PIO_ERROR_INTR_DISABLE                       (0UL<<2)
#define         PCI_ATA_PIO_ERROR_INTR_ENABLE                        (1UL<<2)

#define PCI_ATA_COMMAND_REG                                   (PCI_BASE + 0x130)
#define     PCI_ATA_COMMAND_ENTRIES_MASK                           0x000000FF
#define     PCI_ATA_COMMAND_ENTRIES_SHIFT                                 0
#define     PCI_ATA_QUEUE_SIZE_MASK                                0x0000FF00
#define     PCI_ATA_QUEUE_SIZE_SHIFT                                      8
#define     PCI_ATA_CMD_DEVICE_MASK                                0x000000FF
#define     PCI_ATA_CMD_DEVICE_SHIFT                                      0
#define     PCI_ATA_CMD_FEATURE_MASK                               0x0000FF00
#define     PCI_ATA_CMD_FEATURE_SHIFT                                     8
#define     PCI_ATA_CMD_SECTOR_COUNT_MASK                          0x00FF0000
#define     PCI_ATA_CMD_SECTOR_COUNT_SHIFT                               16
#define     PCI_ATA_CMD_NUM_SECTORS_MASK                           0xFF000000
#define     PCI_ATA_CMD_NUM_SECTORS_SHIFT                                24
#define     PCI_ATA_CMD_CYL_LOW_MASK                               0x000000FF
#define     PCI_ATA_CMD_CYL_LOW_SHIFT                                     0
#define     PCI_ATA_CMD_CYL_HIGH_MASK                              0x0000FF00
#define     PCI_ATA_CMD_CYL_HIGH_SHIFT                                    8
#define     PCI_ATA_CMD_DEV_HEAD_MASK                              0x00FF0000
#define     PCI_ATA_CMD_DEV_HEAD_SHIFT                                   16
#define     PCI_ATA_CMD_COMMAND_MASK                               0xFF000000
#define     PCI_ATA_CMD_COMMAND_SHIFT                                    24
#define     PCI_ATA_CMD_ENABLE_MASK                                0x000000FF
#define     PCI_ATA_CMD_ENABLE_SHIFT                                      0
#define     PCI_ATA_CMD_TAG_MASK                                   0x0000FF00
#define     PCI_ATA_CMD_TAG_SHIFT                                         8
#define PCI_ATA_CMD0(numsec,seccnt,feat,dev)                                  \
                     (((numsec)<<PCI_ATA_CMD_NUM_SECTORS_SHIFT)  |            \
                      ((seccnt)<<PCI_ATA_CMD_SECTOR_COUNT_SHIFT) |            \
                      ((feat)<<PCI_ATA_CMD_FEATURE_SHIFT) | (dev))
#define PCI_ATA_CMD1(cmd,devhead,cylhigh,cyllow)                              \
                     (((cmd)<<PCI_ATA_CMD_COMMAND_SHIFT)      |               \
                      ((devhead)<<PCI_ATA_CMD_DEV_HEAD_SHIFT) |               \
                      ((cylhigh)<<PCI_ATA_CMD_CYL_HIGH_SHIFT) | (cyllow))
#define PCI_ATA_CMD2(addr) (addr)
#define PCI_ATA_CMD3(tag,en)                                                  \
                     (((tag)<<PCI_ATA_CMD_TAG_SHIFT) | (en))

#define PCI_ATA_STATUS_REG                                    (PCI_BASE + 0x134)
#define     PCI_ATA_STATUS_TAG_MASK                                0x000000FF
#define     PCI_ATA_STATUS_TAG_SHIFT                                      0
#define     PCI_ATA_STATUS_MASK                                    0x0000FF00
#define     PCI_ATA_STATUS_SHIFT                                          8
#define         PCI_ATA_STATUS_NOT_COMPLETE                          (0UL<<8)
#define         PCI_ATA_STATUS_NORMAL_COMPLETION                     (1UL<<8)
#define         PCI_ATA_STATUS_PIO1_ERROR                            (5UL<<8)
#define         PCI_ATA_STATUS_PIO2_ERROR                            (6UL<<8)
#define         PCI_ATA_STATUS_PIO3_ERROR                            (7UL<<8)
#define         PCI_ATA_STATUS_PIO1_TIMEOUT                          (9UL<<8)
#define         PCI_ATA_STATUS_PIO2_TIMEOUT                         (10UL<<8)
#define         PCI_ATA_STATUS_PIO3_TIMEOUT                         (11UL<<8)
#define     PCI_ATA_READ_DATA_MASK                                 0x00FF0000
#define     PCI_ATA_READ_DATA_SHIFT                                      16
#define     PCI_ATA_STATUS_ENTRIES_MASK                            0xFF000000
#define     PCI_ATA_STATUS_ENTRIES_SHIFT                                 24

#define PCI_ATA_DEBUG_REG                                     (PCI_BASE + 0x170)
#define     PCI_ATA_DMA_REQ_STATUS_MASK                            0x00000001
#define     PCI_ATA_DMA_REQ_STATUS_SHIFT                                  0
#define         PCI_ATA_DMA_REQ_STATUS_INACTIVE                      (0UL<<0)
#define         PCI_ATA_DMA_REQ_STATUS_ACTIVE                        (1UL<<0)
#define     PCI_ATA_DMA_ACK_STATUS_MASK                            0x00000002
#define     PCI_ATA_DMA_ACK_STATUS_SHIFT                                  1
#define         PCI_ATA_DMA_ACK_STATUS_INACTIVE                      (0UL<<1)
#define         PCI_ATA_DMA_ACK_STATUS_ACTIVE                        (1UL<<1)
#define     PCI_ATA_IF_STATE_MASK                                  0x000FF000
#define     PCI_ATA_IF_STATE_SHIFT                                       12
#define     PCI_ATA_MWDMA_STATE_MASK                               0x00F00000
#define     PCI_ATA_MWDMA_STATE_SHIFT                                    20
#define     PCI_ATA_UDMA_STATE_MASK                                0xFF000000
#define     PCI_ATA_UDMA_STATE_SHIFT                                     24

#define PCI_ATA_DEBUG2_REG                                    (PCI_BASE + 0x174)
#define     PCI_ATA_FIFO_ENTRIES_MASK                              0x0000003F
#define     PCI_ATA_FIFO_ENTRIES_SHIFT                                    0
#define     PCI_ATA_DMA_COUNT_MASK                                 0xFFFFFFC0
#define     PCI_ATA_DMA_COUNT_SHIFT                                       6

#define PCI_ATA_KEY_LOOKUP_BASE                               (PCI_BASE + 0x180)
#define PCI_ATA_KEY_LOOKUP_0_REG                              (PCI_BASE + 0x180)
#define PCI_ATA_KEY_LOOKUP_1_REG                              (PCI_BASE + 0x184)
#define PCI_ATA_KEY_LOOKUP_2_REG                              (PCI_BASE + 0x188)
#define PCI_ATA_KEY_LOOKUP_3_REG                              (PCI_BASE + 0x18C)
#define PCI_ATA_KEY_LOOKUP_4_REG                              (PCI_BASE + 0x190)
#define PCI_ATA_KEY_LOOKUP_5_REG                              (PCI_BASE + 0x194)
#define PCI_ATA_KEY_LOOKUP_6_REG                              (PCI_BASE + 0x198)
#define PCI_ATA_KEY_LOOKUP_7_REG                              (PCI_BASE + 0x19C)
#define PCI_ATA_KEY_LOOKUP_8_REG                              (PCI_BASE + 0x1A0)
#define PCI_ATA_KEY_LOOKUP_9_REG                              (PCI_BASE + 0x1A4)
#define PCI_ATA_KEY_LOOKUP_A_REG                              (PCI_BASE + 0x1A8)
#define PCI_ATA_KEY_LOOKUP_B_REG                              (PCI_BASE + 0x1AC)
#define PCI_ATA_KEY_LOOKUP_C_REG                              (PCI_BASE + 0x1B0)
#define PCI_ATA_KEY_LOOKUP_D_REG                              (PCI_BASE + 0x1B4)
#define PCI_ATA_KEY_LOOKUP_E_REG                              (PCI_BASE + 0x1B8)
#define PCI_ATA_KEY_LOOKUP_F_REG                              (PCI_BASE + 0x1BC)
#define     PCI_ATA_KEY_LOOKUP_PID_MASK                            0x00001FFF
#define     PCI_ATA_KEY_LOOKUP_PID_SHIFT                                  0

#define PCI_ATA_KEY_BASE                                      (PCI_BASE + 0x200)
#define PCI_ATA_KEY_0L_REG                                    (PCI_BASE + 0x200)
#define PCI_ATA_KEY_0H_REG                                    (PCI_BASE + 0x204)
#define PCI_ATA_KEY_1L_REG                                    (PCI_BASE + 0x208)
#define PCI_ATA_KEY_1H_REG                                    (PCI_BASE + 0x20C)
#define PCI_ATA_KEY_2L_REG                                    (PCI_BASE + 0x210)
#define PCI_ATA_KEY_2H_REG                                    (PCI_BASE + 0x214)
#define PCI_ATA_KEY_3L_REG                                    (PCI_BASE + 0x218)
#define PCI_ATA_KEY_3H_REG                                    (PCI_BASE + 0x21C)
#define PCI_ATA_KEY_4L_REG                                    (PCI_BASE + 0x220)
#define PCI_ATA_KEY_4H_REG                                    (PCI_BASE + 0x224)
#define PCI_ATA_KEY_5L_REG                                    (PCI_BASE + 0x228)
#define PCI_ATA_KEY_5H_REG                                    (PCI_BASE + 0x22C)
#define PCI_ATA_KEY_6L_REG                                    (PCI_BASE + 0x230)
#define PCI_ATA_KEY_6H_REG                                    (PCI_BASE + 0x234)
#define PCI_ATA_KEY_7L_REG                                    (PCI_BASE + 0x238)
#define PCI_ATA_KEY_7H_REG                                    (PCI_BASE + 0x23C)
#define PCI_ATA_KEY_8L_REG                                    (PCI_BASE + 0x240)
#define PCI_ATA_KEY_8H_REG                                    (PCI_BASE + 0x244)
#define PCI_ATA_KEY_9L_REG                                    (PCI_BASE + 0x248)
#define PCI_ATA_KEY_9H_REG                                    (PCI_BASE + 0x24C)
#define PCI_ATA_KEY_AL_REG                                    (PCI_BASE + 0x250)
#define PCI_ATA_KEY_AH_REG                                    (PCI_BASE + 0x254)
#define PCI_ATA_KEY_BL_REG                                    (PCI_BASE + 0x258)
#define PCI_ATA_KEY_BH_REG                                    (PCI_BASE + 0x25C)
#define PCI_ATA_KEY_CL_REG                                    (PCI_BASE + 0x260)
#define PCI_ATA_KEY_CH_REG                                    (PCI_BASE + 0x264)
#define PCI_ATA_KEY_DL_REG                                    (PCI_BASE + 0x268)
#define PCI_ATA_KEY_DH_REG                                    (PCI_BASE + 0x26C)
#define PCI_ATA_KEY_EL_REG                                    (PCI_BASE + 0x270)
#define PCI_ATA_KEY_EH_REG                                    (PCI_BASE + 0x274)
#define PCI_ATA_KEY_FL_REG                                    (PCI_BASE + 0x278)
#define PCI_ATA_KEY_FH_REG                                    (PCI_BASE + 0x27C)

/******************************/
/* System Controller          */
/* Reset and Power Management */
/******************************/
#define RST_BASE (ASX0_BASE + 0)

#define RST_STATUS_REG                                         (RST_BASE + 0x00)
#define     RST_STATUS_PO_RESET_MASK                               0x00000001
#define     RST_STATUS_PO_RESET_SHIFT                                     0
#define         RST_STATUS_CLEAR_PO_RESET                            (1UL<<0)
#define     RST_STATUS_TIMEOUT_RESET_MASK                          0x00000004
#define     RST_STATUS_TIMEOUT_RESET_SHIFT                                2
#define         RST_STATUS_CLEAR_TIMEOUT_RESET                       (1UL<<2)
#define     RST_STATUS_STOPMODE_RESET_MASK                         0x00000008
#define     RST_STATUS_STOPMODE_RESET_SHIFT                               3
#define         RST_STATUS_CLEAR_STOPMODE_RESET                      (1UL<<3)
#define     RST_STATUS_SOFT_RESET_MASK                             0x00000010
#define     RST_STATUS_SOFT_RESET_SHIFT                                   4
#define         RST_STATUS_CLEAR_SOFT_RESET                          (1UL<<4)
#define     RST_STATUS_PLL_RESET_MASK                              0x00000020
#define     RST_STATUS_PLL_RESET_SHIFT                                    5
#define         RST_STATUS_CLEAR_PLL_RESET                           (1UL<<5)
#define     RST_STATUS_SMC_RESET_MASK                              0x00000040
#define     RST_STATUS_SMC_RESET_SHIFT                                    6
#define         RST_STATUS_CLEAR_SMC_RESET                           (1UL<<6)

/*
 * Any read from the SUSPEND or STOP registers causes the relevant power-down
 * mode to be entered. No bit definitions are necessary.
 */
#define RST_SUSPEND_REG                                        (RST_BASE + 0x04)
#define RST_STOP_REG                                           (RST_BASE + 0x08)

/* RST_WAKEUP_CTRL_REG and RST_WAKEUP_STAT_REG use the same bit definitions. */
#define RST_WAKEUP_CTRL_REG                                    (RST_BASE + 0x0C)
#define RST_WAKEUP_STAT_REG                                    (RST_BASE + 0x10)
#define     RST_WAKEUP_RTC_MASK                                    0x00000001
#define     RST_WAKEUP_RTC_SHIFT                                          0
#define         RST_WAKEUP_RTC                                       (1UL<<0)
#define     RST_WAKEUP_GPIO_MASK                                   0x00000002
#define     RST_WAKEUP_GPIO_SHIFT                                         1
#define         RST_WAKEUP_GPIO                                      (1UL<<1)
#define     RST_WAKEUP_IR_MASK                                     0x00000004
#define     RST_WAKEUP_IR_SHIFT                                           2
#define         RST_WAKEUP_IR                                        (1UL<<2)
#define     RST_WAKEUP_UART1_MASK                                  0x00000008
#define     RST_WAKEUP_UART1_SHIFT                                        3
#define         RST_WAKEUP_UART1                                     (1UL<<3)
#define     RST_WAKEUP_UART2_MASK                                  0x00000010
#define     RST_WAKEUP_UART2_SHIFT                                        4
#define         RST_WAKEUP_UART2                                     (1UL<<4)
#define     RST_WAKEUP_PULSE_MASK                                  0x00000020
#define     RST_WAKEUP_PULSE_SHIFT                                        5
#define         RST_WAKEUP_PULSE                                     (1UL<<5)
#define     RST_WAKEUP_UART3_MASK                                  0x00000040
#define     RST_WAKEUP_UART3_SHIFT                                        6
#define         RST_WAKEUP_UART3                                     (1UL<<6)

#define RST_REMAP_REG                                          (RST_BASE + 0x14)
#define     RST_REMAP_BIT_MASK                                     0x00000001
#define     RST_REMAP_BIT_SHIFT                                           0
#define         RST_REMAP_BIT                                        (1UL<<1)

#define RST_PLL_STATUS_REG                                     (RST_BASE + 0x18)
#define     RST_PLL_STATUS_MPG_PLL_MASK                            0x00000001
#define     RST_PLL_STATUS_MPG_PLL_SHIFT                                  0
#define     RST_PLL_STATUS_AUDIO_PLL_MASK                          0x00000002
#define     RST_PLL_STATUS_AUDIO_PLL_SHIFT                                1
#define     RST_PLL_STATUS_ARM_PLL_MASK                            0x00000004
#define     RST_PLL_STATUS_ARM_PLL_SHIFT                                  2
#define     RST_PLL_STATUS_MEM_PLL_MASK                            0x00000008
#define     RST_PLL_STATUS_MEM_PLL_SHIFT                                  3
#define     RST_PLL_STATUS_USB_PLL_MASK                            0x00000010
#define     RST_PLL_STATUS_USB_PLL_SHIFT                                  4

#define RST_SOFTRESET_REG                                      (RST_BASE + 0x1C)
#define         RST_SOFTRESET                                      0xFFFFFFFF

#define RST_SCRATCH_REG                                        (RST_BASE + 0x24)
#define     RST_SCRATCH_BOOT_MASK                                  0x0000000F
#define     RST_SCRATCH_BOOT_SHIFT                                        0
#define         RST_SCRATCH_BOOT_ICE                                      0
#define         RST_SCRATCH_BOOT_SERIAL                             (15UL<<0)
#define         RST_SCRATCH_BOOT_IMAGE1                              (1UL<<0)
#define         RST_SCRATCH_BOOT_IMAGE2                              (2UL<<0)
#define         RST_SCRATCH_BOOT_IMAGE3                              (3UL<<0)
#define         RST_SCRATCH_BOOT_IMAGE4                              (4UL<<0)
#define         RST_SCRATCH_BOOT_CODELDREXT                          (5UL<<0)
#define     RST_SCRATCH_CFG_EEPROM_VALID_MASK                      0x00000010
#define     RST_SCRATCH_CFG_EEPROM_VALID_SHIFT                            4
#define         RST_SCRATCH_CFG_EEPROM_VALID                         (1UL<<4)
#define     RST_SCRATCH_SERIAL_CKPT_MASK                           0x00000020
#define     RST_SCRATCH_SERIAL_CKPT_SHIFT                                 5
#define         RST_SCRATCH_SERIAL_CKPT_ENABLE                       (1UL<<5)

#define RST_RELEASE_PROCESSOR_REG                              (RST_BASE + 0x28)

#define RST_GRESET_REG                                         (RST_BASE + 0x2C) 
#define     RST_GRESET_ARM_MASK                                    0x00000002    
#define     RST_GRESET_ARM_SHIFT                                          1      
#define         RST_GRESET_ARM                                       (1UL<<1)    
#define     RST_GRESET_EXT_MASK                                    0x00000004    
#define     RST_GRESET_EXT_SHIFT                                          2      
#define         RST_GRESET_EXT                                       (1UL<<2)    
#define     RST_GRESET_ASX_MASK                                    0x00000008    
#define     RST_GRESET_ASX_SHIFT                                          3      
#define         RST_GRESET_ASX                                       (1UL<<3)    
#define     RST_GRESET_CLK27_MASK                                  0x00000010    
#define     RST_GRESET_CLK27_SHIFT                                        4      
#define         RST_GRESET_CLK27                                     (1UL<<4)    
#define     RST_GRESET_CLK_VIDEO_MASK                              0x00000020    
#define     RST_GRESET_CLK_VIDEO_SHIFT                                    5      
#define         RST_GRESET_CLK_VIDEO                                 (1UL<<5)    
#define     RST_GRESET_MEM_MASK                                    0x00000040    
#define     RST_GRESET_MEM_SHIFT                                          6      
#define         RST_GRESET_MEM                                       (1UL<<6)    
#define     RST_GRESET_PCI_MASK                                    0x00000080    
#define     RST_GRESET_PCI_SHIFT                                          7      
#define         RST_GRESET_PCI                                       (1UL<<7)    
#define     RST_GRESET_ASPL_MASK                                   0x00000100    
#define     RST_GRESET_ASPL_SHIFT                                         8      
#define         RST_GRESET_ASPL                                      (1UL<<8)    
#define     RST_GRESET_GXA_MASK                                    0x00000400    
#define     RST_GRESET_GXA_SHIFT                                         10      
#define         RST_GRESET_GXA                                       (1UL<<10)    
#define     RST_GRESET_PARSER_MASK                                 0x00000800    
#define     RST_GRESET_PARSER_SHIFT                                      11      
#define         RST_GRESET_PARSER                                    (1UL<<11)    
#define     RST_GRESET_SATA_MASK                                   0x02000000
#define     RST_GRESET_SATA_SHIFT                                        25
#define         RST_GRESET_SATA                                      (1UL<<25)

#define RST_LPCONFIG_REG                                       (RST_BASE + 0x30)
#define     RST_LPCONFIG_RESET_ENABLE_MASK                         0x00000001
#define     RST_LPCONFIG_RESET_ENABLE_SHIFT                               0
#define         RST_LPCONFIG_RESET_ENABLE                            (1UL<<0)
#define     RST_LPCONFIG_SHUTDOWN_AUD_PLL_MASK                     0x00000020
#define     RST_LPCONFIG_SHUTDOWN_AUD_PLL_SHIFT                           5
#define         RST_LPCONFIG_SHUTDOWN_AUD_PLL                        (1UL<<5)
#define     RST_LPCONFIG_SHUTDOWN_ARM_PLL_MASK                     0x00000040
#define     RST_LPCONFIG_SHUTDOWN_ARM_PLL_SHIFT                           6
#define         RST_LPCONFIG_SHUTDOWN_ARM_PLL                        (1UL<<6)
#define     RST_LPCONFIG_SHUTDOWN_MEM_PLL_MASK                     0x00000080
#define     RST_LPCONFIG_SHUTDOWN_MEM_PLL_SHIFT                           7
#define         RST_LPCONFIG_SHUTDOWN_MEM_PLL                        (1UL<<7)
#define     RST_LPCONFIG_SHUTDOWN_USB_PLL_MASK                     0x00000100
#define     RST_LPCONFIG_SHUTDOWN_USB_PLL_SHIFT                           8
#define         RST_LPCONFIG_SHUTDOWN_USB_PLL                        (1UL<<8)

#define RST_LPCLOCK_REG                                        (RST_BASE + 0x34)
#define     RST_LPCLOCK_AUD_MASK                                   0x00000001
#define     RST_LPCLOCK_AUD_SHIFT                                         0
#define         RST_LPCLOCK_AUD_OFF                                  (1UL<<0)
#define     RST_LPCLOCK_ASX_MASK                                   0x00000002
#define     RST_LPCLOCK_ASX_SHIFT                                         1
#define         RST_LPCLOCK_ASX_OFF                                  (1UL<<1)
#define     RST_LPCLOCK_CLK27_MASK                                 0x00000004
#define     RST_LPCLOCK_CLK27_SHIFT                                       2
#define         RST_LPCLOCK_CLK27_OFF                                (1UL<<2)
#define     RST_LPCLOCK_MPEG_MASK                                  0x00000008
#define     RST_LPCLOCK_MPEG_SHIFT                                        3
#define         RST_LPCLOCK_MPEG_OFF                                 (1UL<<3)
#define     RST_LPCLOCK_MEM_MASK                                   0x00000020
#define     RST_LPCLOCK_MEM_SHIFT                                         5
#define         RST_LPCLOCK_MEM_OFF                                  (1UL<<5)
#define     RST_LPCLOCK_PCI_MASK                                   0x00000040
#define     RST_LPCLOCK_PCI_SHIFT                                         6
#define         RST_LPCLOCK_PCI_OFF                                  (1UL<<6)
#define     RST_LPCLOCK_ASB_MASK                                   0x00000100
#define     RST_LPCLOCK_ASB_SHIFT                                         8
#define         RST_LPCLOCK_ASB_OFF                                  (1UL<<8)
#define     RST_LPCLOCK_ARM_MASK                                   0x00000200
#define     RST_LPCLOCK_ARM_SHIFT                                         9
#define         RST_LPCLOCK_ARM_OFF                                  (1UL<<9)
#define     RST_LPCLOCK_USB_MASK                                   0x00000800
#define     RST_LPCLOCK_USB_SHIFT                                        11
#define         RST_LPCLOCK_USB_OFF                                 (1UL<<11)
#define     RST_LPCLOCK_GXA_MASK                                   0x00001000
#define     RST_LPCLOCK_GXA_SHIFT                                        12
#define         RST_LPCLOCK_GXA_OFF                                 (1UL<<12)
#define     RST_LPCLOCK_PAW_MASK                                   0x00002000
#define     RST_LPCLOCK_PAW_SHIFT                                        13
#define         RST_LPCLOCK_PAW_OFF                                 (1UL<<13)

#define RST_LPRESET_REG                                        (RST_BASE + 0x38)
#define     RST_LPRESET_AUD_MASK                                   0x00000001
#define     RST_LPRESET_AUD_SHIFT                                         0
#define         RST_LPRESET_AUD_RESET                                (1UL<<0)
#define     RST_LPRESET_ASX_MASK                                   0x00000002
#define     RST_LPRESET_ASX_SHIFT                                         1
#define         RST_LPRESET_ASX_RESET                                (1UL<<1)
#define     RST_LPRESET_CLK27_MASK                                 0x00000004
#define     RST_LPRESET_CLK27_SHIFT                                       2
#define         RST_LPRESET_CLK27_RESET                              (1UL<<2)
#define     RST_LPRESET_MPEG_MASK                                  0x00000008
#define     RST_LPRESET_MPEG_SHIFT                                        3
#define         RST_LPRESET_MPEG_RESET                               (1UL<<3)
#define     RST_LPRESET_MEM_MASK                                   0x00000020
#define     RST_LPRESET_MEM_SHIFT                                         5
#define         RST_LPRESET_MEM_RESET                                (1UL<<5)
#define     RST_LPRESET_PCI_MASK                                   0x00000040
#define     RST_LPRESET_PCI_SHIFT                                         6
#define         RST_LPRESET_PCI_RESET                                (1UL<<6)
#define     RST_LPRESET_EVID_MASK                                  0x00000080
#define     RST_LPRESET_EVID_SHIFT                                        7
#define         RST_LPRESET_EVID_RESET                               (1UL<<7)
#define     RST_LPRESET_ASB_MASK                                   0x00000100
#define     RST_LPRESET_ASB_SHIFT                                         8
#define         RST_LPRESET_ASB_RESET                                (1UL<<8)
#define     RST_LPRESET_ARM_MASK                                   0x00000200
#define     RST_LPRESET_ARM_SHIFT                                         9
#define         RST_LPRESET_ARM_RESET                                (1UL<<9)
#define     RST_LPRESET_USB_MASK                                   0x00000800
#define     RST_LPRESET_USB_SHIFT                                        11
#define         RST_LPRESET_USB_RESET                               (1UL<<11)
#define     RST_LPRESET_GXA_MASK                                   0x00001000
#define     RST_LPRESET_GXA_SHIFT                                        12
#define         RST_LPRESET_GXA_RESET                               (1UL<<12)
#define     RST_LPRESET_PAW_MASK                                   0x00002000
#define     RST_LPRESET_PAW_SHIFT                                        13
#define         RST_LPRESET_PAW_RESET                               (1UL<<13)

#define RST_LPTIMER_REG                                        (RST_BASE + 0x3C)
#define     RST_LPTIMER_MASK                                       0x0000FFFF
#define     RST_LPTIMER_SHIFT                                             0

#define RST_PWR_MNGMNT_REG                                     (RST_BASE + 0x40)
#define     RST_PWR_MNGMNT_DRM0_MASK                               0x0000000F
#define     RST_PWR_MNGMNT_DRM0_SHIFT                                     0
#define     RST_PWR_MNGMNT_DRM1_MASK                               0x000000F0
#define     RST_PWR_MNGMNT_DRM1_SHIFT                                     4
#define     RST_PWR_MNGMNT_TSP0_MASK                               0x00000100
#define     RST_PWR_MNGMNT_TSP0_SHIFT                                     8
#define     RST_PWR_MNGMNT_TSP1_MASK                               0x00000200
#define     RST_PWR_MNGMNT_TSP1_SHIFT                                     9
#define     RST_PWR_MNGMNT_TSP2_MASK                               0x00000400
#define     RST_PWR_MNGMNT_TSP2_SHIFT                                    10
#define     RST_PWR_MNGMNT_TSP3_MASK                               0x00000800
#define     RST_PWR_MNGMNT_TSP3_SHIFT                                    11
#define     RST_PWR_MNGMNT_TSS_MASK                                0x00001000
#define     RST_PWR_MNGMNT_TSS_SHIFT                                     12
#define     RST_PWR_MNGMNT_PVC_MASK                                0x00002000
#define     RST_PWR_MNGMNT_PVC_SHIFT                                     13
#define     RST_PWR_MNGMNT_DAC_MASK                                0x00004000
#define     RST_PWR_MNGMNT_DAC_SHIFT                                     14
#define     RST_PWR_MNGMNT_APP_MASK                                0x00008000
#define     RST_PWR_MNGMNT_APP_SHIFT                                     15

#define RST_SCRATCH2_REG                                       (RST_BASE + 0x50)
#define RST_SCRATCH3_REG                                       (RST_BASE + 0x54)
#define RST_SCRATCH4_REG                                       (RST_BASE + 0x58)
#define RST_SCRATCH5_REG                                       (RST_BASE + 0x5C)

#define RST_PUSHBTN_RESET_CTL_REG                              (RST_BASE + 0x74)
#define     RST_PUSHBTN_RESET_CTL_ENABLE_MASK                      0x00000001
#define     RST_PUSHBTN_RESET_CTL_ENABLE_SHIFT                            0
#define         RST_PUSHBTN_RESET_CTL_DISABLE                        (0UL<<0)
#define         RST_PUSHBTN_RESET_CTL_ENABLE                         (1UL<<0)
#define     RST_PUSHBTN_RESET_CTL_POLARITY_MASK                    0x00000002
#define     RST_PUSHBTN_RESET_CTL_POLARITY_SHIFT                          1
#define         RST_PUSHBTN_RESET_CTL_ACTIVE_LOW                     (0UL<<1)
#define         RST_PUSHBTN_RESET_CTL_ACTIVE_HIGH                    (1UL<<1)
#define     RST_PUSHBTN_RESET_CTL_DEBOUNCE_MASK                    0xFFFFFF00
#define     RST_PUSHBTN_RESET_CTL_DEBOUNCE_SHIFT                          8

#define RST_PUSHBTN_RESET_TIMER_REG                            (RST_BASE + 0x78)
#define     RST_PUSHBTN_RESET_TIMER_MASK                           0x00FFFFFF
#define     RST_PUSHBTN_RESET_TIMER_SHIFT                                 0

#define RST_SMARTCRD_RESET_CTL_REG                             (RST_BASE + 0x7C)
#define     RST_SMARTCRD_RESET_1_REMOVE_MASK                       0x00020000
#define     RST_SMARTCRD_RESET_1_REMOVE_SHIFT                            17
#define     RST_SMARTCRD_RESET_1_INSERT_MASK                       0x00010000
#define     RST_SMARTCRD_RESET_1_INSERT_SHIFT                            16
#define     RST_SMARTCRD_RESET_0_REMOVE_MASK                       0x00000200
#define     RST_SMARTCRD_RESET_0_REMOVE_SHIFT                             9
#define     RST_SMARTCRD_RESET_0_INSERT_MASK                       0x00000100
#define     RST_SMARTCRD_RESET_0_INSERT_SHIFT                             8
#define     RST_SMARTCRD_RESET_ENABLE_MASK                         0x00000001
#define     RST_SMARTCRD_RESET_ENABLE_SHIFT                               0

#define RST_PREFETCH_MONITOR_REG                               (RST_BASE + 0x80)
#define     RST_PREFETCH_MONITOR_BUFF0_MASK                            0x000000FF
#define     RST_PREFETCH_MONITOR_BUFF0_SHIFT                                  0
#define     RST_PREFETCH_MONITOR_BUFF1_MASK                            0x0000FF00
#define     RST_PREFETCH_MONITOR_BUFF1_SHIFT                                  8
#define     RST_PREFETCH_MONITOR_BUFF2_MASK                            0x00FF0000
#define     RST_PREFETCH_MONITOR_BUFF2_SHIFT                                 16
#define     RST_PREFETCH_MONITOR_BUFF3_MASK                            0xFF000000
#define     RST_PREFETCH_MONITOR_BUFF3_SHIFT                                 24

#define RST_HARDWARE_PAGETABLE_CTRL_REGION0_REG                (RST_BASE + 0xA0)
#define RST_HARDWARE_PAGETABLE_CTRL_REGION1_REG                (RST_BASE + 0xA4) 
#define RST_HARDWARE_PAGETABLE_CTRL_REGION2_REG                (RST_BASE + 0xA8) 
#define RST_HARDWARE_PAGETABLE_CTRL_REGION3_REG                (RST_BASE + 0xAC) 
#define RST_HARDWARE_PAGETABLE_CTRL_REGION4_REG                (RST_BASE + 0xB0) 
#define RST_HARDWARE_PAGETABLE_CTRL_REGION5_REG                (RST_BASE + 0xB4) 
#define RST_HARDWARE_PAGETABLE_CTRL_REGION6_REG                (RST_BASE + 0xB8) 
#define RST_HARDWARE_PAGETABLE_CTRL_REGION7_REG                (RST_BASE + 0xBC) 
#define     RST_HARDWARE_PAGETABLE_CTRL_BUFFERABLE_MASK                0x00000001
#define     RST_HARDWARE_PAGETABLE_CTRL_BUFFERABLE_SHIFT                      0
#define         RST_HARDWARE_PAGETABLE_CTRL_BUFFERABLE                   (1UL<<0)
#define     RST_HARDWARE_PAGETABLE_CTRL_CACHEABLE_MASK                 0x00000002
#define     RST_HARDWARE_PAGETABLE_CTRL_CACHEABLE_SHIFT                       1
#define         RST_HARDWARE_PAGETABLE_CTRL_CACHEABLE                    (1UL<<1)
#define     RST_HARDWARE_PAGETABLE_CTRL_PERMISSIONS_MASK               0x0000000C
#define     RST_HARDWARE_PAGETABLE_CTRL_PERMISSIONS_SHIFT                     2
#define         RST_HARDWARE_PAGETABLE_CTRL_PERMISSIONS_NONE             (0UL<<2)
#define         RST_HARDWARE_PAGETABLE_CTRL_PERMISSIONS_XXX1             (1UL<<2)
#define         RST_HARDWARE_PAGETABLE_CTRL_PERMISSIONS_XXX2             (2UL<<2)
#define         RST_HARDWARE_PAGETABLE_CTRL_PERMISSIONS_ALL              (3UL<<2)
#define     RST_HARDWARE_PAGETABLE_CTRL_SIZE_MASK                      0x0000FFF0
#define     RST_HARDWARE_PAGETABLE_CTRL_SIZE_SHIFT                            4
#define     RST_HARDWARE_PAGETABLE_CTRL_DOMAIN_MASK                    0x000F0000
#define     RST_HARDWARE_PAGETABLE_CTRL_DOMAIN_SHIFT                          16
#define     RST_HARDWARE_PAGETABLE_CTRL_ADDRESS_MASK                   0xFFF00000
#define     RST_HARDWARE_PAGETABLE_CTRL_ADDRESS_SHIFT                         20

#define RST_ADVANCED_SECURITY_REG                              (RST_BASE + 0xE0)

#define RST_HARDWARE_PAGETABLE_BASE                            (RST_BASE + 0x8000)

/*****************/
/* UART & HSUART */
/*****************/
/*****************************************************************************
 *
 *     SER_DATA_REG                                                       0x00
 *     SER_BRD_LOW_REG                                                    0x00
 *     SER_INT_ENABLE_REG                                                 0x04
 *     SER_BRD_HIGH_REG                                                   0x04
 *     SER_FIFO_CTRL_REG                                                  0x08
 *     SER_FRAME_CTRL_REG                                                 0x0C
 *     SER_STATUS_REG                                                     0x14
 *     SER_IRLVL_REG                                                      0x18
 *     SER_IRDA_CTRL_REG                                                  0x20
 *     SER_TX_FIFO_STATUS_REG                                             0x28
 *     SER_RX_FIFO_STATUS_REG                                             0x2c
 *     SER_BRD_FRACTIONAL_REG                                             0x30
 *     SER_EXT_CTRL_REG                                                   0x3C
 *
 ****************************************************************************/
#define SER_BASE                (ASX0_BASE + 0x10000)
#define HSUART_BASE             (HSX_BASE  + 0x40000)
/* TODO: Change to 4 when HSUART support is added to LLSER */
#define SER_NUM_PORTS           3
/* #define NUM_SER_BANKS           3 seems redundant */
#define SER_BANK_SIZE           0x1000
#define SER_BASE_UNIT(n)        ((n == 3) ? (HSUART_BASE) : (SER_BASE+SER_BANK_SIZE*(n)))
#define SER_BASE_UART1          (SER_BASE_UNIT(0))
#define SER_BASE_UART2          (SER_BASE_UNIT(1))
#define SER_BASE_UART3          (SER_BASE_UNIT(2))
#define SER_BASE_HSUART1        (SER_BASE_UNIT(3))

#define SER_FIFO_DEPTH              16

#define SER_DATA_REG                                   0x00000000
#define     SER_DATA_DATA_MASK                         0x000000FF
#define     SER_DATA_DATA_SHIFT                               0
#define SER_BRD_LOW_REG                                0x00000000
#define     SER_BRD_LOW_VALUE_MASK                     0x000000FF
#define     SER_BRD_LOW_VALUE_SHIFT                           0
#define SER_INT_ENABLE_REG                             0x00000004
#define     SER_INT_ENABLE_RXFIFO_MASK                 0x00000001
#define     SER_INT_ENABLE_RXFIFO_SHIFT                       0  
#define     SER_INT_ENABLE_RXOVERRUN_MASK              0x00000002
#define     SER_INT_ENABLE_RXOVERRUN_SHIFT                    1  
#define     SER_INT_ENABLE_PARITYERROR_MASK            0x00000004
#define     SER_INT_ENABLE_PARITYERROR_SHIFT                  2  
#define     SER_INT_ENABLE_FRAMINGERROR_MASK           0x00000008
#define     SER_INT_ENABLE_FRAMINGERROR_SHIFT                 3  
#define     SER_INT_ENABLE_BREAKRECEIVED_MASK          0x00000010
#define     SER_INT_ENABLE_BREAKRECEIVED_SHIFT                4  
#define     SER_INT_ENABLE_TXFIFO_MASK                 0x00000020
#define     SER_INT_ENABLE_TXFIFO_SHIFT                       5  
#define     SER_INT_ENABLE_TXIDLE_MASK                 0x00000040
#define     SER_INT_ENABLE_TXIDLE_SHIFT                       6  
#define     SER_INT_ENABLE_RXFIFOERROR_MASK            0x00000080
#define     SER_INT_ENABLE_RXFIFOERROR_SHIFT                  7  
#define SER_BRD_HIGH_REG                               0x00000004
#define     SER_BRD_HIGH_VALUE_MASK                    0x000000FF
#define     SER_BRD_HIGH_VALUE_SHIFT                          0
#define SER_FIFO_CTRL_REG                              0x00000008
#define     SER_FIFO_CTRL_RXFIFOCLEAR_MASK             0x00000002
#define     SER_FIFO_CTRL_RXFIFOCLEAR_SHIFT                   1
#define     SER_FIFO_CTRL_TXFIFOCLEAR_MASK             0x00000004
#define     SER_FIFO_CTRL_TXFIFOCLEAR_SHIFT                   2
#define     SER_FIFO_CTRL_TXFIFOTHRESHOLD_MASK         0x00000030
#define     SER_FIFO_CTRL_TXFIFOTHRESHOLD_SHIFT               4
#define     SER_FIFO_CTRL_RXFIFOTHRESHOLD_MASK         0x000000C0
#define     SER_FIFO_CTRL_RXFIFOTHRESHOLD_SHIFT               6
#define SER_FRAME_CTRL_REG                             0x0000000C
#define     SER_FRAME_CTRL_DATA8BIT_MASK               0x00000001
#define     SER_FRAME_CTRL_DATA8BIT_SHIFT                     0  
#define     SER_FRAME_CTRL_LOOPBACK_MASK               0x00000002
#define     SER_FRAME_CTRL_LOOPBACK_SHIFT                     1  
#define     SER_FRAME_CTRL_TX2STOPBITS_MASK            0x00000004
#define     SER_FRAME_CTRL_TX2STOPBITS_SHIFT                  2  
#define     SER_FRAME_CTRL_PARITYCHECK_MASK            0x00000008
#define     SER_FRAME_CTRL_PARITYCHECK_SHIFT                  3  
#define     SER_FRAME_CTRL_EVENPARITY_MASK             0x00000010
#define     SER_FRAME_CTRL_EVENPARITY_SHIFT                   4  
#define     SER_FRAME_CTRL_PARITYOVERRIDE_MASK         0x00000020
#define     SER_FRAME_CTRL_PARITYOVERRIDE_SHIFT               5  
#define     SER_FRAME_CTRL_TXBREAK_MASK                0x00000040
#define     SER_FRAME_CTRL_TXBREAK_SHIFT                      6  
#define     SER_FRAME_CTRL_BAUDDIVISORSELECT_MASK      0x00000080
#define     SER_FRAME_CTRL_BAUDDIVISORSELECT_SHIFT            7  
#define SER_STATUS_REG                                 0x00000014
#define     SER_STATUS_RXFIFOSERVICE_MASK              0x00000001
#define     SER_STATUS_RXFIFOSERVICE_SHIFT                    0  
#define     SER_STATUS_RXFIFOOVERRUN_MASK              0x00000002
#define     SER_STATUS_RXFIFOOVERRUN_SHIFT                    1  
#define     SER_STATUS_PARITYERROR_MASK                0x00000004
#define     SER_STATUS_PARITYERROR_SHIFT                      2  
#define     SER_STATUS_FRAMINGERROR_MASK               0x00000008
#define     SER_STATUS_FRAMINGERROR_SHIFT                     3  
#define     SER_STATUS_BREAKRECEIVED_MASK              0x00000010
#define     SER_STATUS_BREAKRECEIVED_SHIFT                    4  
#define     SER_STATUS_TXFIFOSERVICE_MASK              0x00000020
#define     SER_STATUS_TXFIFOSERVICE_SHIFT                    5  
#define     SER_STATUS_TXIDLE_MASK                     0x00000040
#define     SER_STATUS_TXIDLE_SHIFT                           6  
#define     SER_STATUS_RXERROR_MASK                    0x00000080
#define     SER_STATUS_RXERROR_SHIFT                          7  
#define SER_IRLVL_REG                                  0x00000018
#define     SER_IRLVL_LEVEL_MASK                       0x0000000F
#define     SER_IRLVL_LEVEL_SHIFT                             0
#define SER_IRDA_CTRL_REG                              0x00000020
#define     SER_IRDA_CTRL_ENABLE_MASK                  0x00000001
#define     SER_IRDA_CTRL_ENABLE_SHIFT                        0
#define SER_TX_FIFO_STATUS_REG                         0x00000028
#define     SER_FIFO_STATUS_NUMDATA_MASK               0x0000001F
#define     SER_FIFO_STATUS_NUMDATA_SHIFT                     0
#define SER_RX_FIFO_STATUS_REG                         0x0000002c
#define SER_BRD_FRACTIONAL_REG                         0x00000030
#define SER_EXT_CTRL_REG                               0x0000003C
#define     SER_EXT_CTRL_HSM_MASK                      0x00000080
#define     SER_EXT_CTRL_HSM_SHIFT                            7
#define     SER_EXT_CTRL_OSP_MASK                      0x00000040
#define     SER_EXT_CTRL_OSP_SHIFT                            6
#define     SER_EXT_CTRL_RTS_MASK                      0x00000020
#define     SER_EXT_CTRL_RTS_SHIFT                            5
#define     SER_EXT_CTRL_DMATX_MASK                    0x00000010
#define     SER_EXT_CTRL_DMATX_SHIFT                          4
#define     SER_EXT_CTRL_DMARX_MASK                    0x00000008
#define     SER_EXT_CTRL_DMARX_SHIFT                          3
#define     SER_EXT_CTRL_FCEN_MASK                     0x00000004
#define     SER_EXT_CTRL_FCEN_SHIFT                           2
#define     SER_EXT_CTRL_RXFC_MASK                     0x00000003
#define     SER_EXT_CTRL_RXFC_SHIFT                           0
#define     SER_EXT_CTRL_RXFC_ONE                      0
#define     SER_EXT_CTRL_RXFC_FOUR                     1
#define     SER_EXT_CTRL_RXFC_EIGHT                    2
#define     SER_EXT_CTRL_RXFC_FRTN                     3

#define SER_NUM_BASE(x)                 ( (x == 3) ? (HSUART_BASE) : (SER_BASE + (x)*SER_BANK_SIZE) )

#define SER_NUM_DATA_REG(x)             (SER_DATA_REG           + (SER_NUM_BASE(x)))
#define SER_NUM_BRD_LOW_REG(x)          (SER_BRD_LOW_REG        + (SER_NUM_BASE(x)))
#define SER_NUM_INT_ENABLE_REG(x)       (SER_INT_ENABLE_REG     + (SER_NUM_BASE(x)))
#define SER_NUM_BRD_HIGH_REG(x)         (SER_BRD_HIGH_REG       + (SER_NUM_BASE(x)))
#define SER_NUM_FIFO_CTRL_REG(x)        (SER_FIFO_CTRL_REG      + (SER_NUM_BASE(x)))
#define SER_NUM_FRAME_CTRL_REG(x)       (SER_FRAME_CTRL_REG     + (SER_NUM_BASE(x)))
#define SER_NUM_STATUS_REG(x)           (SER_STATUS_REG         + (SER_NUM_BASE(x)))
#define SER_NUM_IRLVL_REG(x)            (SER_IRLVL_REG          + (SER_NUM_BASE(x)))
#define SER_NUM_IRDA_CTRL_REG(x)        (SER_IRDA_CTRL_REG      + (SER_NUM_BASE(x)))
#define SER_NUM_TX_FIFO_STATUS_REG(x)   (SER_TX_FIFO_STATUS_REG + (SER_NUM_BASE(x)))
#define SER_NUM_RX_FIFO_STATUS_REG(x)   (SER_RX_FIFO_STATUS_REG + (SER_NUM_BASE(x)))
#define SER_NUM_BRD_FRACTIONAL_REG(x)   (SER_BRD_FRACTIONAL_REG + (SER_NUM_BASE(x)))
#define SER_NUM_EXT_CRTL_REG(x)         ( (x != 3) ? (NULL) : (SER_EXT_CTRL_REG + SER_NUM_BASE(x)) )

/* Bit positions to use when writing whole register at once */
#define SER_INT_RX_FIFO     0x01
#define SER_INT_RX_OVERRUN  0x02
#define SER_INT_PARITY_ERR  0x04
#define SER_INT_FRAME_ERR   0x08
#define SER_INT_BREAK       0x10
#define SER_INT_TX_FIFO     0x20
#define SER_INT_TX_IDLE     0x40
#define SER_INT_RX_FIFO_ERR 0x80

#define SER_RXTHRESH_CHAR 0x00
#define SER_RXTHRESH_25   0x01
#define SER_RXTHRESH_50   0x02
#define SER_RXTHRESH_75   0x03

#define SER_TXTHRESH_25    0x00
#define SER_TXTHRESH_50    0x01
#define SER_TXTHRESH_75    0x02
#define SER_TXTHRESH_EMPTY 0x03

#define SER_FRAME_CTRL_PARITY_EVEN  1
#define SER_FRAME_CTRL_PARITY_ODD   0
#define SER_FRAME_CTRL_STOPBITS_1   0
#define SER_FRAME_CTRL_STOPBITS_2   1
#define SER_FRAME_CTRL_DATA_7BITS   0
#define SER_FRAME_CTRL_DATA_8BITS   1

#define SER_IRLVL_NOINT           0x1
#define SER_IRLVL_RXERR           0x6
#define SER_IRLVL_RXDATA          0x4
#define SER_IRLVL_RXDATAPRESENT   0xC
#define SER_IRLVL_TXDATA          0x2


/***************************************/
/* SMARTCARD                           */
/* Needs to be verified and moved here */
/***************************************/

/**********/
/* Timers */
/**********/
/******************************************************************************
 *
 *     TIM_VALUE_REG                                  (TIM_BASE + 0x00)
 *     TIM_LIMIT_REG                                  (TIM_BASE + 0x04)
 *     TIM_MODE_REG                                   (TIM_BASE + 0x08)
 *     TIM_BASE_REG                                   (TIM_BASE + 0x0C)
 *     TIM_INT_STATUS_REG                             (TIM_BASE + 0x100)
 *
 *****************************************************************************/

/* predefined timer assignments */
#define SYS_TIMER           0
#define WATCHDOG_TIMER      1
#define TIMER_RTC           3

#define TIM_BASE            (ASX0_BASE + 0x30000)
#define NUM_TIM_BANKS       16
#define TIM_BANK_SIZE       0x0010
#define TIM_BASE_UNIT(n)    (TIM_BASE + TIM_BANK_SIZE*(n))

#define TIM_VALUE_REG                                         (TIM_BASE + 0x00)
#define TIM_LIMIT_REG                                         (TIM_BASE + 0x04)
#define TIM_MODE_REG                                          (TIM_BASE + 0x08)
#define     TIM_ENABLE_MASK                                       0x00000001
#define     TIM_ENABLE_SHIFT                                             0
#define     TIM_DONT_WRAP_MASK                                    0x00000002
#define     TIM_DONT_WRAP_SHIFT                                          1
#define     TIM_WATCHDOG_ENABLE_MASK                              0x00000004
#define     TIM_WATCHDOG_ENABLE_SHIFT                                    2
#define     TIM_INT_ENABLE_MASK                                   0x00000008
#define     TIM_INT_ENABLE_SHIFT                                         3
#define     TIM_RTC_TRIGGER_MASK                                  0x00000010
#define     TIM_RTC_TRIGGER_SHIFT                                        4
#define TIM_BASE_REG                                          (TIM_BASE + 0x0C)
#define TIM_INT_STATUS_REG                                    (TIM_BASE + 0x100)

#define TIMER_NUM_VALUE_REG(x) (TIM_VALUE_REG + ((x) << 4))
#define TIMER_NUM_LIMIT_REG(x) (TIM_LIMIT_REG + ((x) << 4))
#define TIMER_NUM_MODE_REG(x)  (TIM_MODE_REG  + ((x) << 4))
#define TIMER_NUM_BASE_REG(x)  (TIM_BASE_REG  + ((x) << 4))

/* Definitions allowing access to the mode register as a HW_DWORD */

#define TIMER_ENABLE   0x00000001
#define TIMER_DONTWRAP 0x00000002
#define TIMER_WATCHDOG 0x00000004

#define DIV_54MHz_TO_1MHz                          0x00000036
#define DIV_54MHz_TO_1000Hz                        0x0000D2F0
#define DIV_54MHz_TO_100Hz                         0x00083D60
#define DIV_54MHz_TO_1Hz                           0x0337F980


/***************/
/* SYSTEM REGS */
/***************/
#define SREGS_BASE          (ASX0_BASE + 0x40000)

/*********************/
/* PLLs and Clocking */
/*********************/
#define PLL_BASE            (SREGS_BASE + 0)

#ifndef PLL_MPG0_VCO_VALUE
   #define PLL_MPG0_VCO_VALUE 594000000
#endif

#ifndef PLL_MPG1_VCO_VALUE
   #define PLL_MPG1_VCO_VALUE 594000000
#endif

#ifndef PLL_CPU_VCO_VALUE
   #define PLL_CPU_VCO_VALUE 400000000
#endif

#ifndef PLL_MEM_VCO_VALUE
   #define PLL_MEM_VCO_VALUE 333000000
#endif

#ifndef PLL_USB_VCO_VALUE
   #define PLL_USB_VCO_VALUE 200000000
#endif

#define PLL_MPG0_INTFRAC_REG                                   (PLL_BASE + 0)
#define     PLL_MPG0_INTFRAC_FRAC_MASK                             0x01FFFFFF
#define     PLL_MPG0_INTFRAC_FRAC_SHIFT                                   0
#define     PLL_MPG0_INTFRAC_INT_MASK                              0x7E000000
#define     PLL_MPG0_INTFRAC_INT_SHIFT                                   25

#define PLL_MPG1_INTFRAC_REG                                   (PLL_BASE + 0x04)
#define     PLL_MPG1_INTFRAC_FRAC_MASK                             0x01FFFFFF
#define     PLL_MPG1_INTFRAC_FRAC_SHIFT                                   0
#define     PLL_MPG1_INTFRAC_INT_MASK                              0x7E000000
#define     PLL_MPG1_INTFRAC_INT_SHIFT                                   25

#define PLL_ARM_INTFRAC_REG                                    (PLL_BASE + 0x08)
#define     PLL_ARM_INTFRAC_FRAC_MASK                              0x01FFFFFF
#define     PLL_ARM_INTFRAC_FRAC_SHIFT                                    0
#define     PLL_ARM_INTFRAC_INT_MASK                               0x7E000000
#define     PLL_ARM_INTFRAC_INT_SHIFT                                    25

#define PLL_MEM_INTFRAC_REG                                    (PLL_BASE + 0x0C)
#define     PLL_MEM_INTFRAC_FRAC_MASK                              0x01FFFFFF
#define     PLL_MEM_INTFRAC_FRAC_SHIFT                                    0
#define     PLL_MEM_INTFRAC_INT_MASK                               0x7E000000
#define     PLL_MEM_INTFRAC_INT_SHIFT                                    25

#define PLL_USB_CONFIG_REG                                     (PLL_BASE + 0x10)
#define PLL_USB_INTFRAC_REG                                    (PLL_USB_CONFIG_REG)
#define     PLL_USB_INTFRAC_FRAC_MASK                              0x01FFFFFF
#define     PLL_USB_INTFRAC_FRAC_SHIFT                                    0
#define     PLL_USB_INTFRAC_INT_MASK                               0x7E000000
#define     PLL_USB_INTFRAC_INT_SHIFT                                    25

/*
 *  NB: These are the 2 bit values used in the PLL_DIVx registers to 
 *      select the relevant source PLL and NOT the order of the relevant 
 *      PLL's register! It is correct that MPG1PLL and MEMPLL are defined
 *      to the same value here.
 */

#define MPG0PLL 0x00
#define MPG1PLL 0x01
#define MEMPLL  0x01
#define ARMPLL  0x02
#define USBPLL  0x03

#define PLL_DIV0_REG                                           (PLL_BASE + 0x20)
#define     PLL_DIV0_MEMCLK_POSTDIV_MASK                          0x0000003F
#define     PLL_DIV0_MEMCLK_POSTDIV_SHIFT                                0
#define     PLL_DIV0_MEMCLK_SEL_MASK                              0x000000C0
#define     PLL_DIV0_MEMCLK_SEL_SHIFT                                    6
#define     PLL_DIV0_ARMCLK_POSTDIV_MASK                          0x00003F00
#define     PLL_DIV0_ARMCLK_POSTDIV_SHIFT                                8
#define     PLL_DIV0_ARMCLK_SEL_MASK                              0x0000C000
#define     PLL_DIV0_ARMCLK_SEL_SHIFT                                   14
#define     PLL_DIV0_ASXCLK_POSTDIV_MASK                          0x003F0000
#define     PLL_DIV0_ASXCLK_POSTDIV_SHIFT                               16
#define     PLL_DIV0_ASXCLK_SEL_MASK                              0x00C00000
#define     PLL_DIV0_ASXCLK_SEL_SHIFT                                   22
#define     PLL_DIV0_PCICLK_POSTDIV_MASK                          0x3F000000
#define     PLL_DIV0_PCICLK_POSTDIV_SHIFT                               24
#define     PLL_DIV0_PCICLK_SEL_MASK                              0xC0000000
#define     PLL_DIV0_PCICLK_SEL_SHIFT                                   30

#define PLL_DIV1_REG                                           (PLL_BASE + 0x24)
#define     PLL_DIV1_MCXCLK_POSTDIV_MASK                          0x0000003F
#define     PLL_DIV1_MCXCLK_POSTDIV_SHIFT                                0
#define     PLL_DIV1_MCXCLK_SEL_MASK                              0x000000C0
#define     PLL_DIV1_MCXCLK_SEL_SHIFT                                    6
#define     PLL_DIV1_MPG0CLK_POSTDIV_MASK                         0x00003F00
#define     PLL_DIV1_MPG0CLK_POSTDIV_SHIFT                               8
#define     PLL_DIV1_MPG0CLK_SEL_MASK                             0x0000C000
#define     PLL_DIV1_MPG0CLK_SEL_SHIFT                                  14
#define     PLL_DIV1_DNTCLK_POSTDIV_MASK                          0x003F0000
#define     PLL_DIV1_DNTCLK_POSTDIV_SHIFT                               16
#define     PLL_DIV1_DNTCLK_SEL_MASK                              0x00C00000
#define     PLL_DIV1_DNTCLK_SEL_SHIFT                                   22
#define     PLL_DIV1_HS0CLK_POSTDIV_MASK                          0x3F000000
#define     PLL_DIV1_HS0CLK_POSTDIV_SHIFT                               24
#define     PLL_DIV1_HS0CLK_SEL_MASK                              0xC0000000
#define     PLL_DIV1_HS0CLK_SEL_SHIFT                                   30

#define PLL_DIV2_REG                                           (PLL_BASE + 0x28)
#define     PLL_DIV2_PIX0CLK_POSTDIV_MASK                         0x0000003F
#define     PLL_DIV2_PIX0CLK_POSTDIV_SHIFT                               0
#define     PLL_DIV2_PIX0CLK_SEL_MASK                             0x000000C0
#define     PLL_DIV2_PIX0CLK_SEL_SHIFT                                   6
#define     PLL_DIV2_PIX1CLK_POSTDIV_MASK                         0x00003F00
#define     PLL_DIV2_PIX1CLK_POSTDIV_SHIFT                               8
#define     PLL_DIV2_PIX1CLK_SEL_MASK                             0x0000C000
#define     PLL_DIV2_PIX1CLK_SEL_SHIFT                                  14
#define     PLL_DIV2_USBCLK_POSTDIV_MASK                          0x003F0000
#define     PLL_DIV2_USBCLK_POSTDIV_SHIFT                               16
#define     PLL_DIV2_USBCLK_SEL_MASK                              0x00C00000
#define     PLL_DIV2_USBCLK_SEL_SHIFT                                   22
#define     PLL_DIV2_BOXCLK_POSTDIV_MASK                          0x3F000000
#define     PLL_DIV2_BOXCLK_POSTDIV_SHIFT                               24
#define     PLL_DIV2_BOXCLK_SEL_MASK                              0xC0000000
#define     PLL_DIV2_BOXCLK_SEL_SHIFT                                   30

#define PLL_DIV3_REG                                           (PLL_BASE + 0x2C)
#define     PLL_DIV3_APPCLK_POSTDIV_MASK                          0x0000003F
#define     PLL_DIV3_APPCLK_POSTDIV_SHIFT                                0
#define     PLL_DIV3_APPCLK_SEL_MASK                              0x000000C0
#define     PLL_DIV3_APPCLK_SEL_SHIFT                                    6
#define     PLL_DIV3_PACCLK_POSTDIV_MASK                          0x00003F00
#define     PLL_DIV3_PACCLK_POSTDIV_SHIFT                                8
#define     PLL_DIV3_PACCLK_SEL_MASK                              0x0000C000
#define     PLL_DIV3_PACCLK_SEL_SHIFT                                   14
#define     PLL_DIV3_PVCCLK_POSTDIV_MASK                          0x003F0000
#define     PLL_DIV3_PVCCLK_POSTDIV_SHIFT                               16
#define     PLL_DIV3_PVCCLK_SEL_MASK                              0x00C00000
#define     PLL_DIV3_PVCCLK_SEL_SHIFT                                   22
#define     PLL_DIV3_TSP0CLK_POSTDIV_MASK                         0x3F000000
#define     PLL_DIV3_TSP0CLK_POSTDIV_SHIFT                              24
#define     PLL_DIV3_TSP0CLK_SEL_MASK                             0xC0000000
#define     PLL_DIV3_TSP0CLK_SEL_SHIFT                                  30

#define PLL_DIV4_REG                                           (PLL_BASE + 0x30)
#define     PLL_DIV4_HS1CLK_POSTDIV_MASK                          0x0000003F
#define     PLL_DIV4_HS1CLK_POSTDIV_SHIFT                                0  
#define     PLL_DIV4_HS1CLK_SEL_MASK                              0x000000C0
#define     PLL_DIV4_HS1CLK_SEL_SHIFT                                    6  
#define     PLL_DIV4_TSP1CLK_POSTDIV_MASK                         0x00003F00
#define     PLL_DIV4_TSP1CLK_POSTDIV_SHIFT                               8
#define     PLL_DIV4_TSP1CLK_SEL_MASK                             0x0000C000
#define     PLL_DIV4_TSP1CLK_SEL_SHIFT                                  14
#define     PLL_DIV4_TSP2CLK_POSTDIV_MASK                         0x003F0000
#define     PLL_DIV4_TSP2CLK_POSTDIV_SHIFT                              16
#define     PLL_DIV4_TSP2CLK_SEL_MASK                             0x00C00000
#define     PLL_DIV4_TSP2CLK_SEL_SHIFT                                  22
#if (CHIP_REV != REV_A_TRINITY)
   #define     PLL_DIV4_TSP3CLK_POSTDIV_MASK                      0x3F000000
   #define     PLL_DIV4_TSP3CLK_POSTDIV_SHIFT                           24
   #define     PLL_DIV4_TSP3CLK_SEL_MASK                          0xC0000000
   #define     PLL_DIV4_TSP3CLK_SEL_SHIFT                               30
#endif /* #if (CHIP_REV != REV_A_TRINITY) */

#if (CHIP_REV != REV_A_TRINITY)
   #define PLL_DIV5_REG                                        (PLL_BASE + 0x34)
   #define     PLL_DIV5_POSTPCLK_POSTDIV_MASK                     0x0000003F
   #define     PLL_DIV5_POSTPCLK_POSTDIV_SHIFT                           0  
   #define     PLL_DIV5_POSTPCLK_SEL_MASK                         0x000000C0
   #define     PLL_DIV5_POSTPCLK_SEL_SHIFT                               6  
   #define     PLL_DIV5_GXACLK_POSTDIV_MASK                       0x00003F00
   #define     PLL_DIV5_GXACLK_POSTDIV_SHIFT                             8
   #define     PLL_DIV5_GXACLK_SEL_MASK                           0x0000C000
   #define     PLL_DIV5_GXACLK_SEL_SHIFT                                14
   /* Note: Following bit positions are read-only */
   #define     PLL_DIV5_SSPCLK_POSTDIV_MASK                       0x003F0000
   #define     PLL_DIV5_SSPCLK_POSTDIV_SHIFT                            16
   #define     PLL_DIV5_SSPCLK_SEL_MASK                           0x00C00000
   #define     PLL_DIV5_SSPCLK_SEL_SHIFT                                22
#endif /* #if (CHIP_REV != REV_A_TRINITY) */


#define PLL_NUM_AUD_CLKS                                                   6
#define PLL_AUD_DIV_REG(x)                                     (PLL_BASE + 0x40 + 4*(x))
#define     PLL_AUD_DIV_NUMERATOR_MASK                            0xffff0000
#define     PLL_AUD_DIV_NUMERATOR_SHIFT                                    16
#define     PLL_AUD_DIV_DENOMINATOR_MASK                          0x0000ffff
#define     PLL_AUD_DIV_DENOMINATOR_SHIFT                                  0

#define PLL_AUD_SELECT_REG                                     (PLL_BASE + 0x80)
#define     PLL_AUD_SEL_DIV_MASK(x)                               (1UL<<(x))
#define     PLL_AUD_SEL_DIV_SHIFT(x)                                       (x)
#define        PLL_AUD_SEL_MPG0_PLL                                        0
#define        PLL_AUD_SEL_MPG1_PLL                                        1

#define PLL_DAA_DIV_REG                                        (PLL_BASE + 0x84)
#define     PLL_DAA_DIV_D4CLK_LOW_DIV_MASK                         0x0000000F
#define     PLL_DAA_DIV_D4CLK_LOW_DIV_SHIFT                               0
#define     PLL_DAA_DIV_D4CLK_HIGH_DIV_MASK                        0x000000F0
#define     PLL_DAA_DIV_D4CLK_HIGH_DIV_SHIFT                              4
#define     PLL_DAA_DIV_DHCLK_LOW_DIV_MASK                         0x00000F00
#define     PLL_DAA_DIV_DHCLK_LOW_DIV_SHIFT                               8
#define     PLL_DAA_DIV_DHCLK_HIGH_DIV_MASK                        0x0000F000
#define     PLL_DAA_DIV_DHCLK_HIGH_DIV_SHIFT                             12
#define     PLL_DAA_DIV_PLLSEL_MASK                                0x00030000
#define     PLL_DAA_DIV_PLLSEL_SHIFT                                     16
#define         PLL_DAA_DIV_PLLSEL_MPG0                             (0UL<<16)
#define         PLL_DAA_DIV_PLLSEL_MEM                              (1UL<<16)
#define         PLL_DAA_DIV_PLLSEL_ARM                              (2UL<<16)
#define         PLL_DAA_DIV_PLLSEL_USB                              (3UL<<16)

#define PLL_ENC_CTRL_REG                                       (PLL_BASE + 0x88)
#define     PLL_ENC_CTRL_CLK0_SELECT_MASK                         0x00000001
#define     PLL_ENC_CTRL_CLK0_SELECT_SHIFT                               0  
#define         PLL_ENC_CTRL_CLK0_PIX0CLK_HALF                    (1UL<<0)
#define         PLL_ENC_CTRL_CLK0_PIX0CLK                         (0UL<<0)
#define     PLL_ENC_CTRL_CLK1_SELECT_MASK                         0x00000002
#define     PLL_ENC_CTRL_CLK1_SELECT_SHIFT                               1  
#define         PLL_ENC_CTRL_CLK1_PIX1CLK_HALF                    (1UL<<1)
#define         PLL_ENC_CTRL_CLK1_PIX1CLK                         (0UL<<1)

#define PLL_CTL_REG                                            (PLL_BASE + 0x90)
#define     PLL_CTL_ENABLE_BYPASS_MASK                             0x0000001F
#define     PLL_CTL_ENABLE_BYPASS_SHIFT                                   0
#define         PLL_CTL_ENABLE_BYPASS_MPGO                           (1UL<<0)
#define         PLL_CTL_ENABLE_BYPASS_MPG1                           (1UL<<1)
#define         PLL_CTL_ENABLE_BYPASS_ARM                            (1UL<<2)
#define         PLL_CTL_ENABLE_BYPASS_MEM                            (1UL<<3)
#define         PLL_CTL_ENABLE_BYPASS_USB                            (1UL<<4)
#define     PLL_CTL_DDS_MASK                                       0x0000FF00
#define     PLL_CTL_DDS_SHIFT                                             8
#define     PLL_CTL_SPMP_MASK                                      0x003F0000
#define     PLL_CTL_SPMP_SHIFT                                           16A

#define PLL_PRESCALE_REG                                       (PLL_BASE + 0x94)
#define     PLL_PRESCALE_MPG0_MASK                                 0x00000003
#define     PLL_PRESCALE_MPG0_SHIFT                                       0
#define     PLL_PRESCALE_MPG1_MASK                                 0x0000000C
#define     PLL_PRESCALE_MPG1_SHIFT                                       2
#define     PLL_PRESCALE_ARM_MASK                                  0x00000030
#define     PLL_PRESCALE_ARM_SHIFT                                        4
#define     PLL_PRESCALE_MEM_MASK                                  0x000000C0
#define     PLL_PRESCALE_MEM_SHIFT                                        6
#define     PLL_PRESCALE_USB_MASK                                  0x00000300
#define     PLL_PRESCALE_USB_SHIFT                                        8

#define     PLL_PRESCALE_VALUE            0x0000FFFF  
#define     PLL_PRESCALE(val) (((val)==0)?2:(((val)==1)?1:(((val)==2)?4:3)))

#define PLL_CLK_OBS_REG                                        (PLL_BASE + 0x98)
#define     PLL_CLK_OBS_CLKSEL_MASK                                0x0000000F
#define     PLL_CLK_OBS_CLKSEL_SHIFT                                      0
#define         PLL_CLK_OBS_CLKSEL_PIX0CLK                           (1UL<<0)
#define         PLL_CLK_OBS_CLKSEL_AUDCLK0                           (2UL<<0)
#define         PLL_CLK_OBS_CLKSEL_ARMCLK_DIV2                       (3UL<<0)
#define         PLL_CLK_OBS_CLKSEL_MEMCLK                            (4UL<<0)
#define         PLL_CLK_OBS_CLKSEL_XTAL_DIV2                         (6UL<<0)
#define         PLL_CLK_OBS_CLKSEL_BOXSTER_CLK                      (10UL<<0)
#define         PLL_CLK_OBS_CLKSEL_XTAL                             (12UL<<0)
#define     PLL_CLK_OBS_CLK_POSTDIV_MASK                           0x000000F0
#define     PLL_CLK_OBS_CLK_POSTDIV_SHIFT                                 4

#define PLL_PIO_CLKCTL_REG                                     (PLL_BASE + 0x9C)
#define     PLL_PIO_CLKCTL_CLK0_PLLSEL_MASK                        0x00000007
#define     PLL_PIO_CLKCTL_CLK0_PLLSEL_SHIFT                              0
#define     PLL_PIO_CLKCTL_CLK0_FRACTDIV_SEL_MASK                  0x00000008
#define     PLL_PIO_CLKCTL_CLK0_FRACTDIV_SEL_SHIFT                        3
#define     PLL_PIO_CLKCTL_CLK0_CTL_MASK                           0x000000F0
#define     PLL_PIO_CLKCTL_CLK0_CTL_SHIFT                                 4
#define     PLL_PIO_CLKCTL_CLK1_PLLSEL_MASK                        0x00000700
#define     PLL_PIO_CLKCTL_CLK1_PLLSEL_SHIFT                              8
#define     PLL_PIO_CLKCTL_CLK1_FRACTDIV_SEL_MASK                  0x00000800
#define     PLL_PIO_CLKCTL_CLK1_FRACTDIV_SEL_SHIFT                       11
#define     PLL_PIO_CLKCTL_CLK1_CTL_MASK                           0x0000F000
#define     PLL_PIO_CLKCTL_CLK1_CTL_SHIFT                                12
#define     PLL_PIO_CLKCTL_CLK2_PLLSEL_MASK                        0x00070000
#define     PLL_PIO_CLKCTL_CLK2_PLLSEL_SHIFT                             16
#define     PLL_PIO_CLKCTL_CLK2_FRACTDIV_SEL_MASK                  0x00080000
#define     PLL_PIO_CLKCTL_CLK2_FRACTDIV_SEL_SHIFT                       19
#define     PLL_PIO_CLKCTL_CLK2_CTL_MASK                           0x00F00000
#define     PLL_PIO_CLKCTL_CLK2_CTL_SHIFT                                20
#define     PLL_PIO_CLKCTL_CLK3_PLLSEL_MASK                        0x07000000
#define     PLL_PIO_CLKCTL_CLK3_PLLSEL_SHIFT                             24
#define     PLL_PIO_CLKCTL_CLK3_FRACTDIV_SEL_MASK                  0x08000000
#define     PLL_PIO_CLKCTL_CLK3_FRACTDIV_SEL_SHIFT                       27
#define     PLL_PIO_CLKCTL_CLK3_CTL_MASK                           0xF0000000
#define     PLL_PIO_CLKCTL_CLK3_CTL_SHIFT                                28
#define         PLL_PIO_CLKCTL_CLK_PLLSEL_MPG0                       (0UL<<0)
#define         PLL_PIO_CLKCTL_CLK_PLLSEL_MPG1                       (1UL<<0)
#define         PLL_PIO_CLKCTL_CLK_PLLSEL_ARM                        (2UL<<0)
#define         PLL_PIO_CLKCTL_CLK_PLLSEL_MEM                        (3UL<<0)
#define         PLL_PIO_CLKCTL_CLK_PLLSEL_USB                        (4UL<<0)

#define PLL_PIO_CLKDIV_REG(x)                             (PLL_BASE + 0xA0 + ((x)<<2))
#define     PLL_PIO_CLKDIV_INT_MASK                                0x0000001F
#define     PLL_PIO_CLKDIV_INT_SHIFT                                      0
#define     PLL_PIO_CLKDIV_FRAC_DENOM_MASK                         0x0000FFFF
#define     PLL_PIO_CLKDIV_FRAC_DENOM_SHIFT                               0
#define     PLL_PIO_CLKDIV_FRAC_NUMER_MASK                         0xFFFF0000
#define     PLL_PIO_CLKDIV_FRAC_NUMER_SHIFT                              16

#define PCI_CLK_DELAY_REG                                      (PLL_BASE + 0xB0)
#define     PCI_CLK_DELAY_SMALL_MASK                               0x000F0000
#define     PCI_CLK_DELAY_SMALL_SHIFT                                    16
#define     PCI_CLK_DELAY_BIG_MASK                                 0x00700000
#define     PCI_CLK_DELAY_BIG_SHIFT                                      20

/* this register is for RevB and beyond */
#define PLL_ANALOG_REG                                         (PLL_BASE + 0xC0)
/* this is revB bit definition */
#define     PLL_ANALOG_VDAC0CLK_SEL_MASK                       0x00000001
#define     PLL_ANALOG_VDAC0CLK_SEL_SHIFT                      0
#define     PLL_ANALOG_ENC0CLK_SEL_MASK                        0x00000002
#define     PLL_ANALOG_ENC0CLK_SEL_SHIFT                       1
#define     PLL_ANALOG_VDAC0CLK_DIVSEL_MASK                    0x0000000C
#define     PLL_ANALOG_VDAC0CLK_DIVSEL_SHIFT                   2
#define     PLL_ANALOG_TRUE_VDAC0_CLK_DIV2_MASK                0x00000010
#define     PLL_ANALOG_TRUE_VDAC0_CLK_DIV2_SHIFT               4
#define     PLL_ANALOG_HE_CLK_DIV2_MASK                        0x00000020
#define     PLL_ANALOG_HE_CLK_DIV2_SHIFT                       5
/* this is revC bit definition */
/* bit 0 ~ 3 are reserved */
#define     PLL_ANALOG_CHAN0_CLK_SEL_MASK                      0x00000030
#define     PLL_ANALOG_CHAN0_CLK_SEL_SHIFT                     4
#define        PLL_ANALOG_CHAN0_CLK_SEL_SD_P                   (0UL<<PLL_ANALOG_CHAN0_CLK_SEL_SHIFT)
#define        PLL_ANALOG_CHAN0_CLK_SEL_SD_I                   (1UL<<PLL_ANALOG_CHAN0_CLK_SEL_SHIFT)
#define        PLL_ANALOG_CHAN0_CLK_SEL_HD                     (2UL<<PLL_ANALOG_CHAN0_CLK_SEL_SHIFT)

#define PLL_CONFIG0_REG                                        (PLL_BASE + 0x100)
#define     PLL_CONFIG0_SW_CONFIG_MASK                             0x00000001
#define     PLL_CONFIG0_SW_CONFIG_SHIFT                                   0
#define     PLL_CONFIG0_DDR_WIDTH_MASK                             0x00000010
#define     PLL_CONFIG0_DDR_WIDTH_SHIFT                                   4
#define         PLL_CONFIG0_DDR_WIDTH_16                             (0UL<<4)
#define         PLL_CONFIG0_DDR_WIDTH_32                             (1UL<<4)
#define     PLL_CONFIG0_IO_ADDR_WIDTH_MASK                         0x00001800 
#define     PLL_CONFIG0_IO_ADDR_WIDTH_SHIFT                              11
#define         PLL_CONFIG0_IO_ADDR_WIDTH_19_BITS                   (0UL<<11)
#define         PLL_CONFIG0_IO_ADDR_WIDTH_20_BITS                   (1UL<<11)
#define         PLL_CONFIG0_IO_ADDR_WIDTH_21_BITS                   (2UL<<11)
#define         PLL_CONFIG0_IO_ADDR_WIDTH_22_BITS                   (3UL<<11)
/* NB: This is intended to overlap the previous definition           */
/*     The meaning of bits 11:12 is determined by the bit 16 setting */
#define     PLL_CONFIG0_PCI_ARM_RESET_MODE_MASK                    0x00000800 
#define     PLL_CONFIG0_PCI_ARM_RESET_MODE_SHIFT                         11
#define         PLL_CONFIG0_PCI_ARM_RESET_HOLD                      (0UL<<11)
#define         PLL_CONFIG0_PCI_ARM_RESET_NORMAL                    (1UL<<11)
#define     PLL_CONFIG0_IO_BUS_MODE_MASK                           0x00010000 
#define     PLL_CONFIG0_IO_BUS_MODE_SHIFT                                16
#define         PLL_CONFIG0_IO_BUS_MODE_PCI                         (0UL<<16)
#define         PLL_CONFIG0_IO_BUS_MODE_STANDARD                    (1UL<<16)
#define     PLL_CONFIG0_PCI_HOSTBRIDGE_ENABLE_MASK                 0x00800000
#define     PLL_CONFIG0_PCI_HOSTBRIDGE_ENABLE_SHIFT                      23
#define         PLL_CONFIG0_PCI_HOSTBRIDGE_ENABLE_PCI_DEVICE        (0UL<<23)
#define         PLL_CONFIG0_PCI_HOSTBRIDGE_ENABLE_PCI_HOST          (1UL<<23)
/* Trinity Rev A has a bug in that bit[27] is actually used for both ROM data */
/* width and Smart Port 1 NDS select, and bit[26] is not used                 */
#define     PLL_CONFIG0_SMART_1_NDS_SELECT_MASK                    0x04000000
#define     PLL_CONFIG0_SMART_1_NDS_SELECT_SHIFT                         26
#define         PLL_CONFIG0_SMART_1_USE_NDS                         (0UL<<26)
#define         PLL_CONFIG0_SMART_1_NO_NDS                          (1UL<<26)
#define     PLL_CONFIG0_ROM_WIDTH_MASK                             0x08000000
#define     PLL_CONFIG0_ROM_WIDTH_SHIFT                                  27
#define         PLL_CONFIG0_ROM_WIDTH_8_BIT                         (0UL<<27)
#define         PLL_CONFIG0_ROM_WIDTH_16_BIT                        (1UL<<27)
#define     PLL_CONFIG0_SMART_0_NDS_SELECT_MASK                    0x10000000
#define     PLL_CONFIG0_SMART_0_NDS_SELECT_SHIFT                         28
#define         PLL_CONFIG0_SMART_0_USE_NDS                         (0UL<<28)
#define         PLL_CONFIG0_SMART_0_NO_NDS                          (1UL<<28)
#define     PLL_CONFIG0_SMART_2_SELECT_MASK                        0x20000000
#define     PLL_CONFIG0_SMART_2_SELECT_SHIFT                             29
#define         PLL_CONFIG0_SMART_2_USED                            (0UL<<29)
#define         PLL_CONFIG0_SMART_2_NO_USED                         (1UL<<29)
#define     PLL_CONFIG0_SMART_1_8004_SELECT_MASK                   0x40000000
#define     PLL_CONFIG0_SMART_1_8004_SELECT_SHIFT                        30
#define         PLL_CONFIG0_SMART_1_USE_8004                        (0UL<<30)
#define         PLL_CONFIG0_SMART_1_NO_8004                         (1UL<<30)
#define     PLL_CONFIG0_PLL_BYPASS_MASK                            0x80000000
#define     PLL_CONFIG0_PLL_BYPASS_SHIFT                                 31 
#define         PLL_CONFIG0_PLL_BYPASS_USE_EXTERNAL_CLK             (0UL<<31)
#define         PLL_CONFIG0_PLL_BYPASS_USE_PLLS                     (1UL<<31)

#define PLL_CONFIG1_REG                                        (PLL_BASE + 0x104)

#define PLL_SREG_MODE_REG                                      (PLL_BASE + 0x10C)
#define     PLL_SREG_MODE_DLL_SYNC_MASK                            0x00000001
#define     PLL_SREG_MODE_DLL_SYNC_SHIFT                                  0
#define         PLL_SREG_MODE_DLL_SYNC_ENABLE                        (1UL<<0)
#define         PLL_SREG_MODE_DLL_SYNC_DISABLE                            0
#define     PLL_SREG_MODE_MEM_PLL_LOCK_POLARITY_MASK               0x00000002
#define     PLL_SREG_MODE_MEM_PLL_LOCK_POLARITY_SHIFT                     1
#define         PLL_SREG_MODE_MEM_PLL_LOCK_POLARITY_ENABLE           (1UL<<1)
#define         PLL_SREG_MODE_MEM_PLL_LOCK_POLARITY_DISABLE               0
#define     PLL_SREG_MODE_PLL_LOCK_CHECK_MASK                      0x00000004
#define     PLL_SREG_MODE_PLL_LOCK_CHECK_SHIFT                            2
#define         PLL_SREG_MODE_PLL_LOCK_CHECK_ENABLE                  (1UL<<2)
#define         PLL_SREG_MODE_PLL_LOCK_CHECK_DISABLE                      0
#define     PLL_SREG_MODE_TIMER_ENABLE_MASK                        0x00000008
#define     PLL_SREG_MODE_TIMER_ENABLE_SHIFT                              3
#define         PLL_SREG_MODE_TIMER_ENABLE                           (1UL<<3)
#define         PLL_SREG_MODE_TIMER_DISABLE                               0
#define     PLL_SREG_MODE_TIMER_VALUE_MASK                         0x0000FF00
#define     PLL_SREG_MODE_TIMER_VALUE_SHIFT                               8

#define PLL_LOCK_CMD_REG                                       (PLL_BASE + 0x120)
#define     PLL_LOCK_CMD_MASK                                      0x000000FF
#define     PLL_LOCK_CMD_SHIFT                                            0
#define         PLL_UNLOCK_CMD1                                        0xF8
#define         PLL_UNLOCK_CMD2                                        0x2B
#define         PLL_LOCK_CMD_VALUE                                     0x00

#define PLL_UNLOCK()              *(LPREG)PLL_LOCK_CMD_REG = PLL_UNLOCK_CMD1; \
                                  *(LPREG)PLL_LOCK_CMD_REG = PLL_UNLOCK_CMD2;
#define PLL_LOCK()                *(LPREG)PLL_LOCK_CMD_REG = PLL_LOCK_CMD_VALUE;

/* needs to go away !!!  #define         PLL_LOCK_MPEG                                        (1UL<<0)*/
#define         PLL_LOCK_MPG0                                        (1UL<<0)
#define         PLL_LOCK_MPG1                                        (1UL<<1)
#define         PLL_LOCK_ARM                                         (1UL<<2)
#define         PLL_LOCK_BUS                                         (1UL<<3)
#define         PLL_LOCK_USB                                         (1UL<<4)
#define         PLL_LOCK_PLLBYPASS                                   (1UL<<8)
#define         PLL_LOCK_ALLDIVIDERS                                 (1UL<<9)
#define         PLL_LOCK_SUSPEND                                     (1UL<<10)
#define         PLL_LOCK_STOP                                        (1UL<<11)

#define PLL_LOCK_STAT_REG                                      (PLL_BASE + 0x124)
#define     PLL_LOCK_STAT_MPEG0_PLL_MASK                           0x00000001
#define     PLL_LOCK_STAT_MPEG0_PLL_SHIFT                                 0
#define         PLL_LOCK_STAT_MPEG0_PLL_WRITE_ENABLE                 (0UL<<0)
#define         PLL_LOCK_STAT_MPEG0_PLL_WRITE_DISABLE                (1UL<<0)
#define     PLL_LOCK_STAT_MPEG1_PLL_MASK                           0x00000002
#define     PLL_LOCK_STAT_MPEG1_PLL_SHIFT                                 1
#define         PLL_LOCK_STAT_MPEG1_PLL_WRITE_ENABLE                 (0UL<<1)
#define         PLL_LOCK_STAT_MPEG1_PLL_WRITE_DISABLE                (1UL<<1)
#define     PLL_LOCK_STAT_ARM_PLL_MASK                             0x00000004
#define     PLL_LOCK_STAT_ARM_PLL_SHIFT                                   2
#define         PLL_LOCK_STAT_ARM_PLL_WRITE_ENABLE                   (0UL<<2)
#define         PLL_LOCK_STAT_ARM_PLL_WRITE_DISABLE                  (1UL<<2)
#define     PLL_LOCK_STAT_BUS_PLL_MASK                             0x00000008
#define     PLL_LOCK_STAT_BUS_PLL_SHIFT                                   3
#define         PLL_LOCK_STAT_BUS_PLL_WRITE_ENABLE                   (0UL<<3)
#define         PLL_LOCK_STAT_BUS_PLL_WRITE_DISABLE                  (1UL<<3)
#define     PLL_LOCK_STAT_USB_MASK                                 0x00000010
#define     PLL_LOCK_STAT_USB_SHIFT                                       4
#define         PLL_LOCK_STAT_USB_PLL_WRITE_ENABLE                   (0UL<<4)
#define         PLL_LOCK_STAT_USB_PLL_WRITE_DISABLE                  (1UL<<4)
#define     PLL_LOCK_STAT_PLL_BYPASS_MASK                          0x00000100
#define     PLL_LOCK_STAT_PLL_BYPASS_SHIFT                                8
#define         PLL_LOCK_STAT_PLL_BYPASS_WRITE_ENABLE                (0UL<<8)
#define         PLL_LOCK_STAT_PLL_BYPASS_WRITE_DISABLE               (1UL<<8)
#define     PLL_LOCK_STAT_ALL_DIVIDER_MASK                         0x00000200
#define     PLL_LOCK_STAT_ALL_DIVIDER_SHIFT                               9
#define         PLL_LOCK_STAT_ALL_DIVIDER_WRITE_ENABLE               (0UL<<9)
#define         PLL_LOCK_STAT_ALL_DIVIDER_WRITE_DISABLE              (1UL<<9)
#define     PLL_LOCK_STAT_SUSPEND_MODE_MASK                        0x00000400
#define     PLL_LOCK_STAT_SUSPEND_MODE_SHIFT                             10
#define         PLL_LOCK_STAT_SUSPEND_MODE_WRITE_ENABLE             (0UL<<10)
#define         PLL_LOCK_STAT_SUSPEND_MODE_WRITE_DISABLE            (1UL<<10)
#define     PLL_LOCK_STAT_STOP_MODE_MASK                           0x00000800
#define     PLL_LOCK_STAT_STOP_MODE_SHIFT                                11
#define         PLL_LOCK_STAT_STOP_MODE_WRITE_ENABLE                (0UL<<11)
#define         PLL_LOCK_STAT_STOP_MODE_WRITE_DISABLE               (1UL<<11)
#define     PLL_LOCK_STAT_GLOBAL_MASK                              0x00002000
#define     PLL_LOCK_STAT_GLOBAL_SHIFT                                   13
#define         PLL_LOCK_STAT_GLOBAL_WRITE_ENABLE                   (0UL<<13)
#define         PLL_LOCK_STAT_GLOBAL_WRITE_DISABLE                  (1UL<<13)
#define     PLL_LOCK_STAT_TIMERS_MASK                              0xFFFF0000
#define     PLL_LOCK_STAT_TIMERS_SHIFT                                    16
#define         PLL_LOCK_STAT_TIMER_0_WRITE_ENABLE                  (0UL<<16)
#define         PLL_LOCK_STAT_TIMER_0_WRITE_DISABLE                 (1UL<<16)
#define         PLL_LOCK_STAT_TIMER_1_WRITE_ENABLE                  (0UL<<17)
#define         PLL_LOCK_STAT_TIMER_1_WRITE_DISABLE                 (1UL<<17)
#define         PLL_LOCK_STAT_TIMER_2_WRITE_ENABLE                  (0UL<<18)
#define         PLL_LOCK_STAT_TIMER_2_WRITE_DISABLE                 (1UL<<18)
#define         PLL_LOCK_STAT_TIMER_3_WRITE_ENABLE                  (0UL<<19)
#define         PLL_LOCK_STAT_TIMER_3_WRITE_DISABLE                 (1UL<<19)
#define         PLL_LOCK_STAT_TIMER_4_WRITE_ENABLE                  (0UL<<20)
#define         PLL_LOCK_STAT_TIMER_4_WRITE_DISABLE                 (1UL<<20)
#define         PLL_LOCK_STAT_TIMER_5_WRITE_ENABLE                  (0UL<<21)
#define         PLL_LOCK_STAT_TIMER_5_WRITE_DISABLE                 (1UL<<21)
#define         PLL_LOCK_STAT_TIMER_6_WRITE_ENABLE                  (0UL<<22)
#define         PLL_LOCK_STAT_TIMER_6_WRITE_DISABLE                 (1UL<<22)
#define         PLL_LOCK_STAT_TIMER_7_WRITE_ENABLE                  (0UL<<23)
#define         PLL_LOCK_STAT_TIMER_7_WRITE_DISABLE                 (1UL<<23)
#define         PLL_LOCK_STAT_TIMER_8_WRITE_ENABLE                  (0UL<<24)
#define         PLL_LOCK_STAT_TIMER_8_WRITE_DISABLE                 (1UL<<24)
#define         PLL_LOCK_STAT_TIMER_9_WRITE_ENABLE                  (0UL<<25)
#define         PLL_LOCK_STAT_TIMER_9_WRITE_DISABLE                 (1UL<<25)
#define         PLL_LOCK_STAT_TIMER_10_WRITE_ENABLE                 (0UL<<26)
#define         PLL_LOCK_STAT_TIMER_10_WRITE_DISABLE                (1UL<<26)
#define         PLL_LOCK_STAT_TIMER_11_WRITE_ENABLE                 (0UL<<27)
#define         PLL_LOCK_STAT_TIMER_11_WRITE_DISABLE                (1UL<<27)
#define         PLL_LOCK_STAT_TIMER_12_WRITE_ENABLE                 (0UL<<28)
#define         PLL_LOCK_STAT_TIMER_12_WRITE_DISABLE                (1UL<<28)
#define         PLL_LOCK_STAT_TIMER_13_WRITE_ENABLE                 (0UL<<29)
#define         PLL_LOCK_STAT_TIMER_13_WRITE_DISABLE                (1UL<<29)
#define         PLL_LOCK_STAT_TIMER_14_WRITE_ENABLE                 (0UL<<30)
#define         PLL_LOCK_STAT_TIMER_14_WRITE_DISABLE                (1UL<<30)
#define         PLL_LOCK_STAT_TIMER_15_WRITE_ENABLE                 (0UL<<31)
#define         PLL_LOCK_STAT_TIMER_15_WRITE_DISABLE                (1UL<<31)

/* CAUTION - The PLL_TEST_REG contains bits that can be read to determine if */
/* certain chip functions are enabled or disabled.  It also contains many    */
/* reserved bits and control bits for test functions.  You should never      */
/* write to this register.                                                   */

#define PLL_TEST_REG                                           (PLL_BASE + 0x170)  
#define     PLL_TEST_ALT_SYSTEM_DISABLE_MASK                       0x00010000
#define     PLL_TEST_ALT_SYSTEM_DISABLE_SHIFT                            16
#define         PLL_TEST_ALT_SYSTEM_ENABLED                         (0UL<<16)
#define         PLL_TEST_ALT_SYSTEM_DISABLED                        (1UL<<16)
#define     PLL_TEST_32BIT_RAM_DISABLE_MASK                        0x00020000
#define     PLL_TEST_32BIT_RAM_DISABLE_SHIFT                             17
#define         PLL_TEST_32BIT_RAM_ENABLED                          (0UL<<17)
#define         PLL_TEST_32BIT_RAM_DISABLED                         (1UL<<17)
#define     PLL_TEST_REMOD_DISABLE_MASK                            0x00040000
#define     PLL_TEST_REMOD_DISABLE_SHIFT                                 18
#define         PLL_TEST_REMOD_ENABLED                              (0UL<<18)
#define         PLL_TEST_REMOD_DISABLED                             (1UL<<18)
#define     PLL_TEST_DEMOD_DISABLE_MASK                            0x00080000
#define     PLL_TEST_DEMOD_DISABLE_SHIFT                                 19
#define         PLL_TEST_DEMOD_ENABLED                              (0UL<<19)
#define         PLL_TEST_DEMOD_DISABLED                             (1UL<<19)
#define     PLL_TEST_DOLBY_DISABLE_MASK                            0x00100000
#define     PLL_TEST_DOLBY_DISABLE_SHIFT                                 20
#define         PLL_TEST_DOLBY_ENABLED                              (0UL<<20)
#define         PLL_TEST_DOLBY_DISABLED                             (1UL<<20)
#define     PLL_TEST_NDS_DISABLE_MASK                              0x00200000
#define     PLL_TEST_NDS_DISABLE_SHIFT                                   21
#define         PLL_TEST_NDS_ENABLED                                (1UL<<21)
#define         PLL_TEST_NDS_DISABLED                               (0UL<<21)
#define     PLL_TEST_MACROVISION_DISABLE_MASK                      0x00400000
#define     PLL_TEST_MACROVISION_DISABLE_SHIFT                           22
#define         PLL_TEST_MACROVISION_ENABLED                        (1UL<<22)
#define         PLL_TEST_MACROVISION_DISABLED                       (0UL<<22)

#define PLL_PAD_FAST_CTRL_REG                                  (PLL_BASE + 0x174)
#define     PLL_FAST_CTRL_DEMOD_I2C_SEL_MASK                       0x00030000
#define     PLL_FAST_CTRL_DEMOD_I2C_SEL_SHIFT                            16
#define         PLL_FAST_CTRL_DEMOD_I2C_BUS_NONE                    (0UL<<16)
#define         PLL_FAST_CTRL_DEMOD_I2C_BUS_0                       (1UL<<16)
#define         PLL_FAST_CTRL_DEMOD_I2C_BUS_1                       (2UL<<16)
#define     PLL_FAST_CTRL_DEMOD_CONNECT_SEL_MASK                   0x00040000
#define     PLL_FAST_CTRL_DEMOD_CONNECT_SEL_SHIFT                        18
#define         PLL_FAST_CTRL_DEMOD_CONNECT_ASX                     (0UL<<18)
#define         PLL_FAST_CTRL_DEMOD_CONNECT_I2C                     (0UL<<18)

#define PLL_PIN_GPIO_MUX0_REG                                  (PLL_BASE + 0x180)
#define         PLL_PIN_GPIO_MUX0_PIO_0                              (1UL<<0)
#define         PLL_PIN_GPIO_MUX0_PIO_1                              (1UL<<1)
#define         PLL_PIN_GPIO_MUX0_UART1TX                            (1UL<<1)
#define         PLL_PIN_GPIO_MUX0_PIO_2                              (1UL<<2)
#define         PLL_PIN_GPIO_MUX0_UART1RX                            (1UL<<2)
#define         PLL_PIN_GPIO_MUX0_PIO_3                              (1UL<<3)
#define         PLL_PIN_GPIO_MUX0_UART2TX                            (1UL<<3)
#define         PLL_PIN_GPIO_MUX0_UART2TX_3                          (1UL<<3)
#define         PLL_PIN_GPIO_MUX0_PIO_4                              (1UL<<4)
#define         PLL_PIN_GPIO_MUX0_UART2RX                            (1UL<<4)
#define         PLL_PIN_GPIO_MUX0_UART2RX_4                          (1UL<<4)
#define         PLL_PIN_GPIO_MUX0_PIO_5                              (1UL<<5)
#define         PLL_PIN_GPIO_MUX0_PIO_6                              (1UL<<6)
#define         PLL_PIN_GPIO_MUX0_PIO_7                              (1UL<<7)
#define         PLL_PIN_GPIO_MUX0_PIO_8                              (1UL<<8)
#define         PLL_PIN_GPIO_MUX0_SSCLK                              (1UL<<8)
#define         PLL_PIN_GPIO_MUX0_PIO_9                              (1UL<<9)
#define         PLL_PIN_GPIO_MUX0_SSCS                               (1UL<<9)
#define         PLL_PIN_GPIO_MUX0_PIO_10                            (1UL<<10)
#define         PLL_PIN_GPIO_MUX0_IR_OUT                            (1UL<<10)
#define         PLL_PIN_GPIO_MUX0_PIO_11                            (1UL<<11)
#define         PLL_PIN_GPIO_MUX0_UART2RX_11                        (1UL<<11)
#define         PLL_PIN_GPIO_MUX0_PIO_12                            (1UL<<12)
#define         PLL_PIN_GPIO_MUX0_IR_IN                             (1UL<<12)
#define         PLL_PIN_GPIO_MUX0_PIO_13                            (1UL<<13)
#define         PLL_PIN_GPIO_MUX0_PIO_14                            (1UL<<14)
#define         PLL_PIN_GPIO_MUX0_UART3TX                           (1UL<<14)
#define         PLL_PIN_GPIO_MUX0_PIO_15                            (1UL<<15)
#define         PLL_PIN_GPIO_MUX0_UART3RX                           (1UL<<15)
#define         PLL_PIN_GPIO_MUX0_PIO_16                            (1UL<<16)
#define         PLL_PIN_GPIO_MUX0_PIO_17                            (1UL<<17)
#define         PLL_PIN_GPIO_MUX0_PIO_18                            (1UL<<18)
#define         PLL_PIN_GPIO_MUX0_MCLK_DCLK                         (1UL<<18)
#define         PLL_PIN_GPIO_MUX0_DAA_PWRCLK                        (1UL<<18)
#define         PLL_PIN_GPIO_MUX0_PIO_19                            (1UL<<19)
#define         PLL_PIN_GPIO_MUX0_MSTB_DCLKN                        (1UL<<19)
#define         PLL_PIN_GPIO_MUX0_DAA_PWRCLKN                       (1UL<<19)
#define         PLL_PIN_GPIO_MUX0_PIO_20                            (1UL<<20)
#define         PLL_PIN_GPIO_MUX0_PIO_21                            (1UL<<21)
#define         PLL_PIN_GPIO_MUX0_MRX_DIBP                          (1UL<<21)
#define         PLL_PIN_GPIO_MUX0_DAA_DATAP                         (1UL<<21)
#define         PLL_PIN_GPIO_MUX0_PIO_22                            (1UL<<22)
#define         PLL_PIN_GPIO_MUX0_MSCLK_DIBN                        (1UL<<22)
#define         PLL_PIN_GPIO_MUX0_DAA_DATAN                         (1UL<<22)
#define         PLL_PIN_GPIO_MUX0_PIO_23                            (1UL<<23)
#define         PLL_PIN_GPIO_MUX0_PIO_24                            (1UL<<24)
#define         PLL_PIN_GPIO_MUX0_PWM                               (1UL<<24)
#define         PLL_PIN_GPIO_MUX0_PIO_25                            (1UL<<25)
#define         PLL_PIN_GPIO_MUX0_PIO_26                            (1UL<<26)
#define         PLL_PIN_GPIO_MUX0_PIO_27                            (1UL<<27)
#define         PLL_PIN_GPIO_MUX0_UHF0                              (1UL<<27)
#define         PLL_PIN_GPIO_MUX0_PIO_28                            (1UL<<28)
#define         PLL_PIN_GPIO_MUX0_PIO_29                            (1UL<<29)
#define         PLL_PIN_GPIO_MUX0_HS1CLK                            (1UL<<29)
#define         PLL_PIN_GPIO_MUX0_PIO_30                            (1UL<<30)
#define         PLL_PIN_GPIO_MUX0_HS1D0                             (1UL<<30)
#define         PLL_PIN_GPIO_MUX0_PIO_31                            (1UL<<31)
#define         PLL_PIN_GPIO_MUX0_HS1D1                             (1UL<<31)

#define PLL_PIN_GPIO_MUX1_REG                                  (PLL_BASE + 0x184)
#define         PLL_PIN_GPIO_MUX1_PIO_32                             (1UL<<0)
#define         PLL_PIN_GPIO_MUX1_HS1D2                              (1UL<<0)
#define         PLL_PIN_GPIO_MUX1_PIO_33                             (1UL<<1)
#define         PLL_PIN_GPIO_MUX1_HS1D3                              (1UL<<1)
#define         PLL_PIN_GPIO_MUX1_PIO_34                             (1UL<<2)
#define         PLL_PIN_GPIO_MUX1_HS1D4                              (1UL<<2)
#define         PLL_PIN_GPIO_MUX1_PIO_35                             (1UL<<3)
#define         PLL_PIN_GPIO_MUX1_HS1D5                              (1UL<<3)
#define         PLL_PIN_GPIO_MUX1_PIO_36                             (1UL<<4)
#define         PLL_PIN_GPIO_MUX1_HS1D6                              (1UL<<4)
#define         PLL_PIN_GPIO_MUX1_PIO_37                             (1UL<<5)
#define         PLL_PIN_GPIO_MUX1_HS1D7                              (1UL<<5)
#define         PLL_PIN_GPIO_MUX1_PIO_38                             (1UL<<6)
#define         PLL_PIN_GPIO_MUX1_HS1SYNC                            (1UL<<6)
#define         PLL_PIN_GPIO_MUX1_PIO_39                             (1UL<<7)
#define         PLL_PIN_GPIO_MUX1_AUDTX_SPDIF                        (1UL<<7)
#define         PLL_PIN_GPIO_MUX1_PIO_40                             (1UL<<8)
#define         PLL_PIN_GPIO_MUX1_PIO_41                             (1UL<<9)
#define         PLL_PIN_GPIO_MUX1_AUDTX0_DEEMP                       (1UL<<9)
#define         PLL_PIN_GPIO_MUX1_PIO_42                            (1UL<<10)
#define         PLL_PIN_GPIO_MUX1_AUDTX0_BITCK                      (1UL<<10)
#define         PLL_PIN_GPIO_MUX1_PIO_43                            (1UL<<11)
#define         PLL_PIN_GPIO_MUX1_HS1ERRAV                          (1UL<<11)
#define         PLL_PIN_GPIO_MUX1_PIO_44                            (1UL<<12)
#define         PLL_PIN_GPIO_MUX1_PIO_45                            (1UL<<13)
#define         PLL_PIN_GPIO_MUX1_PIO_46                            (1UL<<14)
#define         PLL_PIN_GPIO_MUX1_HS1VALEN                          (1UL<<14)
#define         PLL_PIN_GPIO_MUX1_PIO_47                            (1UL<<15)
#define         PLL_PIN_GPIO_MUX1_HS0D0                             (1UL<<15)
#define         PLL_PIN_GPIO_MUX1_PIO_48                            (1UL<<16)
#define         PLL_PIN_GPIO_MUX1_HS0D1                             (1UL<<16)
#define         PLL_PIN_GPIO_MUX1_PIO_49                            (1UL<<17)
#define         PLL_PIN_GPIO_MUX1_HS0D2                             (1UL<<17)
#define         PLL_PIN_GPIO_MUX1_PIO_50                            (1UL<<18)
#define         PLL_PIN_GPIO_MUX1_HS0D3                             (1UL<<18)
#define         PLL_PIN_GPIO_MUX1_PIO_51                            (1UL<<19)
#define         PLL_PIN_GPIO_MUX1_HS0D4                             (1UL<<19)
#define         PLL_PIN_GPIO_MUX1_PIO_52                            (1UL<<20)
#define         PLL_PIN_GPIO_MUX1_HS0D5                             (1UL<<20)
#define         PLL_PIN_GPIO_MUX1_PIO_53                            (1UL<<21)
#define         PLL_PIN_GPIO_MUX1_HS0D6                             (1UL<<21)
#define         PLL_PIN_GPIO_MUX1_PIO_54                            (1UL<<22)
#define         PLL_PIN_GPIO_MUX1_HS0D7                             (1UL<<22)
#define         PLL_PIN_GPIO_MUX1_PIO_55                            (1UL<<23)
#define         PLL_PIN_GPIO_MUX1_HS0CLK                            (1UL<<23)
#define         PLL_PIN_GPIO_MUX1_PIO_56                            (1UL<<24)
#define         PLL_PIN_GPIO_MUX1_HS0VALEN                          (1UL<<24)
#define         PLL_PIN_GPIO_MUX1_PIO_57                            (1UL<<25)
#define         PLL_PIN_GPIO_MUX1_HS0SYNC                           (1UL<<25)
#define         PLL_PIN_GPIO_MUX1_PIO_58                            (1UL<<26)
#define         PLL_PIN_GPIO_MUX1_PIO_59                            (1UL<<27)
#define         PLL_PIN_GPIO_MUX1_PIO_60                            (1UL<<28)
#define         PLL_PIN_GPIO_MUX1_PIO_61                            (1UL<<29)
#define         PLL_PIN_GPIO_MUX1_PIO_62                            (1UL<<30)
#define         PLL_PIN_GPIO_MUX1_HS0ERRAV                          (1UL<<30)
#define         PLL_PIN_GPIO_MUX1_PIO_63                            (1UL<<31)
#define         PLL_PIN_GPIO_MUX1_IO_IORD                           (1UL<<31)

#define PLL_PIN_GPIO_MUX2_REG                                  (PLL_BASE + 0x188)
#define         PLL_PIN_GPIO_MUX2_PIO_64                             (1UL<<0)
#define         PLL_PIN_GPIO_MUX2_IO_IOWR                            (1UL<<0)
#define         PLL_PIN_GPIO_MUX2_PIO_65                             (1UL<<1)
#define         PLL_PIN_GPIO_MUX2_PIO_66                             (1UL<<2)
#define         PLL_PIN_GPIO_MUX2_PIO_67                             (1UL<<3)
#define         PLL_PIN_GPIO_MUX2_HDRDY                              (1UL<<3)
#define         PLL_PIN_GPIO_MUX2_PIO_68                             (1UL<<4)
#define         PLL_PIN_GPIO_MUX2_SSTX                               (1UL<<4)
#define         PLL_PIN_GPIO_MUX2_PIO_69                             (1UL<<5)
#define         PLL_PIN_GPIO_MUX2_SSRX                               (1UL<<5)
#define         PLL_PIN_GPIO_MUX2_PIO_70                             (1UL<<6)
#define         PLL_PIN_GPIO_MUX2_IOREG                              (1UL<<6)
#define         PLL_PIN_GPIO_MUX2_PIO_71                             (1UL<<7)
#define         PLL_PIN_GPIO_MUX2_UART2RX_71                         (1UL<<7)
#define         PLL_PIN_GPIO_MUX2_PIO_72                             (1UL<<8)
#define         PLL_PIN_GPIO_MUX2_UART2TX_72                         (1UL<<8)
#define         PLL_PIN_GPIO_MUX2_PIO_73                             (1UL<<9)
#define         PLL_PIN_GPIO_MUX2_UART2TX_73                         (1UL<<9)
#define         PLL_PIN_GPIO_MUX2_PIO_74                            (1UL<<10)
#define         PLL_PIN_GPIO_MUX2_PIO_75                            (1UL<<11)
#define         PLL_PIN_GPIO_MUX2_PIO_76                            (1UL<<12)
#define         PLL_PIN_GPIO_MUX2_HD_RD                             (1UL<<12)
#define         PLL_PIN_GPIO_MUX2_PIO_77                            (1UL<<13)
#define         PLL_PIN_GPIO_MUX2_HD_ACK                            (1UL<<13)
#define         PLL_PIN_GPIO_MUX2_PIO_78                            (1UL<<14)
#define         PLL_PIN_GPIO_MUX2_HD_REQ                            (1UL<<14)
#define         PLL_PIN_GPIO_MUX2_PIO_79                            (1UL<<15)
#define         PLL_PIN_GPIO_MUX2_HD_WR                             (1UL<<15)
#define         PLL_PIN_GPIO_MUX2_PIO_80                            (1UL<<16)
#define         PLL_PIN_GPIO_MUX2_HDDD00                            (1UL<<16)
#define         PLL_PIN_GPIO_MUX2_PIO_81                            (1UL<<17)
#define         PLL_PIN_GPIO_MUX2_HDDD01                            (1UL<<17)
#define         PLL_PIN_GPIO_MUX2_PIO_82                            (1UL<<18)
#define         PLL_PIN_GPIO_MUX2_HDDD02                            (1UL<<18)
#define         PLL_PIN_GPIO_MUX2_PIO_83                            (1UL<<19)
#define         PLL_PIN_GPIO_MUX2_HDDD03                            (1UL<<19)
#define         PLL_PIN_GPIO_MUX2_PIO_84                            (1UL<<20)
#define         PLL_PIN_GPIO_MUX2_HDDD04                            (1UL<<20)
#define         PLL_PIN_GPIO_MUX2_PIO_85                            (1UL<<21)
#define         PLL_PIN_GPIO_MUX2_HDDD05                            (1UL<<21)
#define         PLL_PIN_GPIO_MUX2_PIO_86                            (1UL<<22)
#define         PLL_PIN_GPIO_MUX2_HDDD06                            (1UL<<22)
#define         PLL_PIN_GPIO_MUX2_PIO_87                            (1UL<<23)
#define         PLL_PIN_GPIO_MUX2_HDDD07                            (1UL<<23)
#define         PLL_PIN_GPIO_MUX2_PIO_88                            (1UL<<24)
#define         PLL_PIN_GPIO_MUX2_HDDD08                            (1UL<<24)
#define         PLL_PIN_GPIO_MUX2_PIO_89                            (1UL<<25)
#define         PLL_PIN_GPIO_MUX2_HDDD09                            (1UL<<25)
#define         PLL_PIN_GPIO_MUX2_PIO_90                            (1UL<<26)
#define         PLL_PIN_GPIO_MUX2_HDDD10                            (1UL<<26)
#define         PLL_PIN_GPIO_MUX2_PIO_91                            (1UL<<27)
#define         PLL_PIN_GPIO_MUX2_HDDD11                            (1UL<<27)
#define         PLL_PIN_GPIO_MUX2_PIO_92                            (1UL<<28)
#define         PLL_PIN_GPIO_MUX2_HDDD12                            (1UL<<28)
#define         PLL_PIN_GPIO_MUX2_PIO_93                            (1UL<<29)
#define         PLL_PIN_GPIO_MUX2_HDDD13                            (1UL<<29)
#define         PLL_PIN_GPIO_MUX2_PIO_94                            (1UL<<30)
#define         PLL_PIN_GPIO_MUX2_HDDD14                            (1UL<<30)
#define         PLL_PIN_GPIO_MUX2_PIO_95                            (1UL<<31)
#define         PLL_PIN_GPIO_MUX2_HDDD15                            (1UL<<31)

#define PLL_PIN_GPIO_MUX3_REG                                  (PLL_BASE + 0x18C)
#define         PLL_PIN_GPIO_MUX3_PIO_96                            (1UL<<0)
#define         PLL_PIN_GPIO_MUX0_IR2_OUT                           (1UL<<0)
#define         PLL_PIN_GPIO_MUX3_PIO_97                            (1UL<<1)
#define         PLL_PIN_GPIO_MUX3_PIO_98                            (1UL<<2)
#define         PLL_PIN_GPIO_MUX3_PIO_99                            (1UL<<3)
#define         PLL_PIN_GPIO_MUX3_PIO_100                           (1UL<<4)
#define         PLL_PIN_GPIO_MUX3_PIO_101                           (1UL<<5)
#define         PLL_PIN_GPIO_MUX3_PIO_102                           (1UL<<6)
#define         PLL_PIN_GPIO_MUX3_PIO_103                           (1UL<<7)
#define         PLL_PIN_GPIO_MUX3_RESETIN                           (1UL<<7)
#define         PLL_PIN_GPIO_MUX3_PIO_104                           (1UL<<8)
#define         PLL_PIN_GPIO_MUX3_SCDA1                             (1UL<<8)
#define         PLL_PIN_GPIO_MUX3_PIO_105                           (1UL<<9)
#define         PLL_PIN_GPIO_MUX3_SCL1                              (1UL<<9)
#define         PLL_PIN_GPIO_MUX3_PIO_106                           (1UL<<10)
#define         PLL_PIN_GPIO_MUX3_DSPKR                             (1UL<<10)
#define         PLL_PIN_GPIO_MUX3_PIO_107                           (1UL<<11)
#define         PLL_PIN_GPIO_MUX3_INTCLK2                           (1UL<<11)
#define         PLL_PIN_GPIO_MUX3_PIO_108                           (1UL<<12)
#define         PLL_PIN_GPIO_MUX3_PIO_109                           (1UL<<13)
#define         PLL_PIN_GPIO_MUX3_PIO_110                           (1UL<<14)
#define         PLL_PIN_GPIO_MUX3_PIO_111                           (1UL<<15)
#define         PLL_PIN_GPIO_MUX3_PIO_112                           (1UL<<16)
#define         PLL_PIN_GPIO_MUX3_PIO_113                           (1UL<<17)
#define         PLL_PIN_GPIO_MUX3_PIO_114                           (1UL<<18)
#define         PLL_PIN_GPIO_MUX3_UART2TX_114                       (1UL<<18)
#define         PLL_PIN_GPIO_MUX3_PIO_115                           (1UL<<19)
#define         PLL_PIN_GPIO_MUX3_UART2RX_115                       (1UL<<19)
#define         PLL_PIN_GPIO_MUX3_PIO_116                           (1UL<<20)
#define         PLL_PIN_GPIO_MUX3_PIO_117                           (1UL<<21)
#define         PLL_PIN_GPIO_MUX3_PIO_118                           (1UL<<22)
#define         PLL_PIN_GPIO_MUX3_UHF1                              (1UL<<22)
#define         PLL_PIN_GPIO_MUX3_PIO_119                           (1UL<<23)
#define         PLL_PIN_GPIO_MUX3_HS2CLK                            (1UL<<23)
#define         PLL_PIN_GPIO_MUX3_PIO_120                           (1UL<<24)
#define         PLL_PIN_GPIO_MUX3_HS2D0                             (1UL<<24)
#define         PLL_PIN_GPIO_MUX3_PIO_121                           (1UL<<25)
#define         PLL_PIN_GPIO_MUX3_HS2D1                             (1UL<<25)
#define         PLL_PIN_GPIO_MUX3_PIO_122                           (1UL<<26)
#define         PLL_PIN_GPIO_MUX3_HS2D2                             (1UL<<26)
#define         PLL_PIN_GPIO_MUX3_PIO_123                           (1UL<<27)
#define         PLL_PIN_GPIO_MUX3_HS2D3                             (1UL<<27)
#define         PLL_PIN_GPIO_MUX3_PIO_124                           (1UL<<28)
#define         PLL_PIN_GPIO_MUX3_HS2D4                             (1UL<<28)
#define         PLL_PIN_GPIO_MUX3_PIO_125                           (1UL<<29)
#define         PLL_PIN_GPIO_MUX3_HS2D5                             (1UL<<29)
#define         PLL_PIN_GPIO_MUX3_PIO_126                           (1UL<<30)
#define         PLL_PIN_GPIO_MUX3_HS2D6                             (1UL<<30)
#define         PLL_PIN_GPIO_MUX3_PIO_127                           (1UL<<31)
#define         PLL_PIN_GPIO_MUX3_HS2D7                             (1UL<<31)

#define PLL_PIN_GPIO_MUX4_REG                                  (PLL_BASE + 0x190)
#define         PLL_PIN_GPIO_MUX4_PIO_128                           (1UL<<0)
#define         PLL_PIN_GPIO_MUX4_HS2ERRAV                          (1UL<<0)
#define         PLL_PIN_GPIO_MUX4_PIO_129                           (1UL<<1)
#define         PLL_PIN_GPIO_MUX4_HS2SYNC                           (1UL<<1)
#define         PLL_PIN_GPIO_MUX4_PIO_130                           (1UL<<2)
#define         PLL_PIN_GPIO_MUX4_HS2VALEN                          (1UL<<2)
#define         PLL_PIN_GPIO_MUX4_PIO_131                           (1UL<<3)
#define         PLL_PIN_GPIO_MUX4_HS7ERRAV                          (1UL<<3)
#define         PLL_PIN_GPIO_MUX4_PIO_132                           (1UL<<4)
#define         PLL_PIN_GPIO_MUX4_HS7SYNC                           (1UL<<4)
#define         PLL_PIN_GPIO_MUX4_PIO_133                           (1UL<<5)
#define         PLL_PIN_GPIO_MUX4_HS7VALEN                          (1UL<<5)
#define         PLL_PIN_GPIO_MUX4_PIO_134                           (1UL<<6)
#define         PLL_PIN_GPIO_MUX4_HS7CLK                            (1UL<<6)
#define         PLL_PIN_GPIO_MUX4_PIO_135                           (1UL<<7)
#define         PLL_PIN_GPIO_MUX4_HS7D0                             (1UL<<7)
#define         PLL_PIN_GPIO_MUX4_PIO_136                           (1UL<<8)
#define         PLL_PIN_GPIO_MUX4_HS6ERRAV                          (1UL<<8)
#define         PLL_PIN_GPIO_MUX4_PIO_137                           (1UL<<9)
#define         PLL_PIN_GPIO_MUX4_HS6SYNC                           (1UL<<9)
#define         PLL_PIN_GPIO_MUX4_PIO_138                           (1UL<<10)
#define         PLL_PIN_GPIO_MUX4_HS6VALEN                          (1UL<<10)
#define         PLL_PIN_GPIO_MUX4_PIO_139                           (1UL<<11)
#define         PLL_PIN_GPIO_MUX4_HS6CLK                            (1UL<<11)
#define         PLL_PIN_GPIO_MUX4_PIO_140                           (1UL<<12)
#define         PLL_PIN_GPIO_MUX4_HS6D0                             (1UL<<12)
#define         PLL_PIN_GPIO_MUX4_PIO_141                           (1UL<<13)
#define         PLL_PIN_GPIO_MUX4_HS5ERRAV                          (1UL<<13)
#define         PLL_PIN_GPIO_MUX4_PIO_142                           (1UL<<14)
#define         PLL_PIN_GPIO_MUX4_HS5SYNC                           (1UL<<14)
#define         PLL_PIN_GPIO_MUX4_PIO_143                           (1UL<<15)
#define         PLL_PIN_GPIO_MUX4_HS5VALEN                          (1UL<<15)
#define         PLL_PIN_GPIO_MUX4_PIO_144                           (1UL<<16)
#define         PLL_PIN_GPIO_MUX4_HS5CLK                            (1UL<<16)
#define         PLL_PIN_GPIO_MUX4_PIO_145                           (1UL<<17)
#define         PLL_PIN_GPIO_MUX4_HS5D0                             (1UL<<17)
#define         PLL_PIN_GPIO_MUX4_PIO_146                           (1UL<<18)
#define         PLL_PIN_GPIO_MUX4_HS4ERRAV                          (1UL<<18)
#define         PLL_PIN_GPIO_MUX4_PIO_147                           (1UL<<19)
#define         PLL_PIN_GPIO_MUX4_HS4SYNC                           (1UL<<19)
#define         PLL_PIN_GPIO_MUX4_PIO_148                           (1UL<<20)
#define         PLL_PIN_GPIO_MUX4_HS4VALEN                          (1UL<<20)
#define         PLL_PIN_GPIO_MUX4_PIO_149                           (1UL<<21)
#define         PLL_PIN_GPIO_MUX4_HS4CLK                            (1UL<<21)
#define         PLL_PIN_GPIO_MUX4_PIO_150                           (1UL<<22)
#define         PLL_PIN_GPIO_MUX4_HS4D0                             (1UL<<22)
#define         PLL_PIN_GPIO_MUX4_PIO_151                           (1UL<<23)
#define         PLL_PIN_GPIO_MUX4_USBD7                             (1UL<<23)
#define         PLL_PIN_GPIO_MUX4_PIO_152                           (1UL<<24)
#define         PLL_PIN_GPIO_MUX4_USBD6                             (1UL<<24)
#define         PLL_PIN_GPIO_MUX4_PIO_153                           (1UL<<25)
#define         PLL_PIN_GPIO_MUX4_USBD5                             (1UL<<25)
#define         PLL_PIN_GPIO_MUX4_PIO_154                           (1UL<<26)
#define         PLL_PIN_GPIO_MUX4_USBD4                             (1UL<<26)
#define         PLL_PIN_GPIO_MUX4_PIO_155                           (1UL<<27)
#define         PLL_PIN_GPIO_MUX4_USBD3                             (1UL<<27)
#define         PLL_PIN_GPIO_MUX4_PIO_156                           (1UL<<28)
#define         PLL_PIN_GPIO_MUX4_USBD2                             (1UL<<28)
#define         PLL_PIN_GPIO_MUX4_PIO_157                           (1UL<<29)
#define         PLL_PIN_GPIO_MUX4_USBD1                             (1UL<<29)
#define         PLL_PIN_GPIO_MUX4_PIO_158                           (1UL<<30)
#define         PLL_PIN_GPIO_MUX4_USBD0                             (1UL<<30)
#define         PLL_PIN_GPIO_MUX4_PIO_159                           (1UL<<31)
#define         PLL_PIN_GPIO_MUX4_USBDIR                            (1UL<<31)

#define PLL_PIN_GPIO_MUX5_REG                                  (PLL_BASE + 0x194)
#define         PLL_PIN_GPIO_MUX5_PIO_160                           (1UL<<0)
#define         PLL_PIN_GPIO_MUX5_USBEND                            (1UL<<0)
#define         PLL_PIN_GPIO_MUX5_PIO_161                           (1UL<<1)
#define         PLL_PIN_GPIO_MUX5_USBNEXT                           (1UL<<1)
#define         PLL_PIN_GPIO_MUX5_PIO_162                           (1UL<<2)
#define         PLL_PIN_GPIO_MUX5_USBCLK                            (1UL<<2)
#define         PLL_PIN_GPIO_MUX5_PIO_163                           (1UL<<3)
#define         PLL_PIN_GPIO_MUX5_HDMI_HTPLG                        (1UL<<3)
#define         PLL_PIN_GPIO_MUX5_PIO_164                           (1UL<<4)
#define         PLL_PIN_GPIO_MUX5_PIO_165                           (1UL<<5)
#define         PLL_PIN_GPIO_MUX5_PIO_166                           (1UL<<6)
#define         PLL_PIN_GPIO_MUX5_INTCLK0                           (1UL<<6)
#define         PLL_PIN_GPIO_MUX5_PIO_167                           (1UL<<7)
#define         PLL_PIN_GPIO_MUX5_INTCLK3                           (1UL<<7)
#define         PLL_PIN_GPIO_MUX5_PIO_168                           (1UL<<8)
#define         PLL_PIN_GPIO_MUX5_PIO_169                           (1UL<<9)
#define         PLL_PIN_GPIO_MUX5_PIO_170                           (1UL<<10)
#define         PLL_PIN_GPIO_MUX5_PIO_171                           (1UL<<11)
#define         PLL_PIN_GPIO_MUX5_PIO_172                           (1UL<<12)
#define         PLL_PIN_GPIO_MUX5_PIO_173                           (1UL<<13)
#define         PLL_PIN_GPIO_MUX5_PIO_174                           (1UL<<14)
#define         PLL_PIN_GPIO_MUX5_PIO_175                           (1UL<<15)
#define         PLL_PIN_GPIO_MUX5_PIO_176                           (1UL<<16)
#define         PLL_PIN_GPIO_MUX5_PIO_177                           (1UL<<17)
#define         PLL_PIN_GPIO_MUX5_PIO_178                           (1UL<<18)
#define         PLL_PIN_GPIO_MUX5_PIO_179                           (1UL<<19)
#define         PLL_PIN_GPIO_MUX5_PIO_180                           (1UL<<20)
#define         PLL_PIN_GPIO_MUX5_PIO_181                           (1UL<<21)
#define         PLL_PIN_GPIO_MUX5_PIO_182                           (1UL<<22)
#define         PLL_PIN_GPIO_MUX5_PIO_183                           (1UL<<23)
#define         PLL_PIN_GPIO_MUX5_PIO_184                           (1UL<<24)
#define         PLL_PIN_GPIO_MUX5_PIO_185                           (1UL<<25)
#define         PLL_PIN_GPIO_MUX5_PIO_186                           (1UL<<26)
#define         PLL_PIN_GPIO_MUX5_PIO_187                           (1UL<<27)
#define         PLL_PIN_GPIO_MUX5_PIO_188                           (1UL<<28)
#define         PLL_PIN_GPIO_MUX5_PIO_189                           (1UL<<29)
#define         PLL_PIN_GPIO_MUX5_PIO_190                           (1UL<<30)
#define         PLL_PIN_GPIO_MUX5_PIO_191                           (1UL<<31)

#define SREG_2ND_PIN_MUX0_REG                                  (PLL_BASE + 0x1C0)
#define         SREG_2ND_PIN_MUX0_PIO_0                              (1UL<<0)
#define         SREG_2ND_PIN_MUX0_PIO_1                              (1UL<<1)
#define         SREG_2ND_PIN_MUX0_PIO_2                              (1UL<<2)
#define         SREG_2ND_PIN_MUX0_PIO_3                              (1UL<<3)
#define         SREG_2ND_PIN_MUX0_PIO_4                              (1UL<<4)
#define         SREG_2ND_PIN_MUX0_PIO_5                              (1UL<<5)
#define         SREG_2ND_PIN_MUX0_PIO_6                              (1UL<<6)
#define         SREG_2ND_PIN_MUX0_PIO_7                              (1UL<<7)
#define         SREG_2ND_PIN_MUX0_PIO_8                              (1UL<<8)
#define         SREG_2ND_PIN_MUX0_PIO_9                              (1UL<<9)
#define         SREG_2ND_PIN_MUX0_PIO_10                            (1UL<<10)
#define         SREG_2ND_PIN_MUX0_PIO_11                            (1UL<<11)
#define         SREG_2ND_PIN_MUX0_PIO_12                            (1UL<<12)
#define         SREG_2ND_PIN_MUX0_PIO_13                            (1UL<<13)
#define         SREG_2ND_PIN_MUX0_PIO_14                            (1UL<<14)
#define         SREG_2ND_PIN_MUX0_PIO_15                            (1UL<<15)
#define         SREG_2ND_PIN_MUX0_PIO_16                            (1UL<<16)
#define         SREG_2ND_PIN_MUX0_PIO_17                            (1UL<<17)
#define         SREG_2ND_PIN_MUX0_PIO_18                            (1UL<<18)
#define         SREG_2ND_PIN_MUX0_INTCLK1                           (1UL<<18)
#define         SREG_2ND_PIN_MUX0_PIO_19                            (1UL<<19)
#define         SREG_2ND_PIN_MUX0_PIO_20                            (1UL<<20)
#define         SREG_2ND_PIN_MUX0_PIO_21                            (1UL<<21)
#define         SREG_2ND_PIN_MUX0_PIO_22                            (1UL<<22)
#define         SREG_2ND_PIN_MUX0_PIO_23                            (1UL<<23)
#define         SREG_2ND_PIN_MUX0_PIO_24                            (1UL<<24)
#define         SREG_2ND_PIN_MUX0_PIO_25                            (1UL<<25)
#define         SREG_2ND_PIN_MUX0_PIO_26                            (1UL<<26)
#define         SREG_2ND_PIN_MUX0_PIO_27                            (1UL<<27)
#define         SREG_2ND_PIN_MUX0_PIO_28                            (1UL<<28)
#define         SREG_2ND_PIN_MUX0_PIO_29                            (1UL<<29)
#define         SREG_2ND_PIN_MUX0_PIO_30                            (1UL<<30)
#define         SREG_2ND_PIN_MUX0_PIO_31                            (1UL<<31)

#define SREG_2ND_PIN_MUX1_REG                                  (PLL_BASE + 0x1C4)
#define         SREG_2ND_PIN_MUX1_PIO_32                             (1UL<<0)
#define         SREG_2ND_PIN_MUX1_PIO_33                             (1UL<<1)
#define         SREG_2ND_PIN_MUX1_PIO_34                             (1UL<<2)
#define         SREG_2ND_PIN_MUX1_PIO_35                             (1UL<<3)
#define         SREG_2ND_PIN_MUX1_PIO_36                             (1UL<<4)
#define         SREG_2ND_PIN_MUX1_PIO_37                             (1UL<<5)
#define         SREG_2ND_PIN_MUX1_PIO_38                             (1UL<<6)
#define         SREG_2ND_PIN_MUX1_PIO_39                             (1UL<<7)
#define         SREG_2ND_PIN_MUX1_INTCLK0                            (1UL<<7)
#define         SREG_2ND_PIN_MUX1_PIO_40                             (1UL<<8)
#define         SREG_2ND_PIN_MUX1_PIO_41                             (1UL<<9)
#define         SREG_2ND_PIN_MUX1_PIO_42                            (1UL<<10)
#define         SREG_2ND_PIN_MUX1_PIO_43                            (1UL<<11)
#define         SREG_2ND_PIN_MUX1_PIO_44                            (1UL<<12)
#define         SREG_2ND_PIN_MUX1_PIO_45                            (1UL<<13)
#define         SREG_2ND_PIN_MUX1_AVCD08                            (1UL<<13)
#define         SREG_2ND_PIN_MUX1_PIO_46                            (1UL<<14)
#define         SREG_2ND_PIN_MUX1_PIO_47                            (1UL<<15)
#define         SREG_2ND_PIN_MUX1_PIO_48                            (1UL<<16)
#define         SREG_2ND_PIN_MUX1_AVCD09                            (1UL<<16)
#define         SREG_2ND_PIN_MUX1_PIO_49                            (1UL<<17)
#define         SREG_2ND_PIN_MUX1_AVCD10                            (1UL<<17)
#define         SREG_2ND_PIN_MUX1_PIO_50                            (1UL<<18)
#define         SREG_2ND_PIN_MUX1_AVCD11                            (1UL<<18)
#define         SREG_2ND_PIN_MUX1_PIO_51                            (1UL<<19)
#define         SREG_2ND_PIN_MUX1_AVCD12                            (1UL<<19)
#define         SREG_2ND_PIN_MUX1_PIO_52                            (1UL<<20)
#define         SREG_2ND_PIN_MUX1_AVCD13                            (1UL<<20)
#define         SREG_2ND_PIN_MUX1_PIO_53                            (1UL<<21)
#define         SREG_2ND_PIN_MUX1_AVCD14                            (1UL<<21)
#define         SREG_2ND_PIN_MUX1_PIO_54                            (1UL<<22)
#define         SREG_2ND_PIN_MUX1_AVCD15                            (1UL<<22)
#define         SREG_2ND_PIN_MUX1_PIO_55                            (1UL<<23)
#define         SREG_2ND_PIN_MUX1_PIO_56                            (1UL<<24)
#define         SREG_2ND_PIN_MUX1_PIO_57                            (1UL<<25)
#define         SREG_2ND_PIN_MUX1_PIO_58                            (1UL<<26)
#define         SREG_2ND_PIN_MUX1_PIO_59                            (1UL<<27)
#define         SREG_2ND_PIN_MUX1_PIO_60                            (1UL<<28)
#define         SREG_2ND_PIN_MUX1_PIO_61                            (1UL<<29)
#define         SREG_2ND_PIN_MUX1_PIO_62                            (1UL<<30)
#define         SREG_2ND_PIN_MUX1_PIO_63                            (1UL<<31)

#define SREG_2ND_PIN_MUX2_REG                                  (PLL_BASE + 0x1C8)
#define         SREG_2ND_PIN_MUX2_PIO_64                             (1UL<<0)
#define         SREG_2ND_PIN_MUX2_PIO_65                             (1UL<<1)
#define         SREG_2ND_PIN_MUX2_PIO_66                             (1UL<<2)
#define         SREG_2ND_PIN_MUX2_PIO_67                             (1UL<<3)
#define         SREG_2ND_PIN_MUX2_HS8D0                              (1UL<<3)
#define         SREG_2ND_PIN_MUX2_PIO_68                             (1UL<<4)
#define         SREG_2ND_PIN_MUX2_PIO_69                             (1UL<<5)
#define         SREG_2ND_PIN_MUX2_PIO_70                             (1UL<<6)
#define         SREG_2ND_PIN_MUX2_PIO_71                             (1UL<<7)
#define         SREG_2ND_PIN_MUX2_PIO_72                             (1UL<<8)
#define         SREG_2ND_PIN_MUX2_PIO_73                             (1UL<<9)
#define         SREG_2ND_PIN_MUX2_PIO_74                            (1UL<<10)
#define         SREG_2ND_PIN_MUX2_PIO_75                            (1UL<<11)
#define         SREG_2ND_PIN_MUX2_PIO_76                            (1UL<<12)
#define         SREG_2ND_PIN_MUX2_HS8CLK                            (1UL<<12)
#define         SREG_2ND_PIN_MUX2_PIO_77                            (1UL<<13)
#define         SREG_2ND_PIN_MUX2_PIO_78                            (1UL<<14)
#define         SREG_2ND_PIN_MUX2_HS8SYNC                           (1UL<<14)
#define         SREG_2ND_PIN_MUX2_PIO_79                            (1UL<<15)
#define         SREG_2ND_PIN_MUX2_HS8VALEN                          (1UL<<15)
#define         SREG_2ND_PIN_MUX2_PIO_80                            (1UL<<16)
#define         SREG_2ND_PIN_MUX2_AUDRX1DATA                        (1UL<<16)
#define         SREG_2ND_PIN_MUX2_PIO_81                            (1UL<<17)
#define         SREG_2ND_PIN_MUX2_AUDRX1BITCK                       (1UL<<17)
#define         SREG_2ND_PIN_MUX2_PIO_82                            (1UL<<18)
#define         SREG_2ND_PIN_MUX2_HS3D6                             (1UL<<18)
#define         SREG_2ND_PIN_MUX2_PIO_83                            (1UL<<19)
#define         SREG_2ND_PIN_MUX2_HS3D4                             (1UL<<19)
#define         SREG_2ND_PIN_MUX2_PIO_84                            (1UL<<20)
#define         SREG_2ND_PIN_MUX2_HS3D2                             (1UL<<20)
#define         SREG_2ND_PIN_MUX2_PIO_85                            (1UL<<21)
#define         SREG_2ND_PIN_MUX2_HS3D0                             (1UL<<21)
#define         SREG_2ND_PIN_MUX2_PIO_86                            (1UL<<22)
#define         SREG_2ND_PIN_MUX2_HS3VALEN                          (1UL<<22)
#define         SREG_2ND_PIN_MUX2_PIO_87                            (1UL<<23)
#define         SREG_2ND_PIN_MUX2_HS3ERRAV                          (1UL<<23)
#define         SREG_2ND_PIN_MUX2_PIO_88                            (1UL<<24)
#define         SREG_2ND_PIN_MUX2_HS3SYNC                           (1UL<<24)
#define         SREG_2ND_PIN_MUX2_PIO_89                            (1UL<<25)
#define         SREG_2ND_PIN_MUX2_HS3CLK                            (1UL<<25)
#define         SREG_2ND_PIN_MUX2_PIO_90                            (1UL<<26)
#define         SREG_2ND_PIN_MUX2_HS3D1                             (1UL<<26)
#define         SREG_2ND_PIN_MUX2_PIO_91                            (1UL<<27)
#define         SREG_2ND_PIN_MUX2_HS3D3                             (1UL<<27)
#define         SREG_2ND_PIN_MUX2_PIO_92                            (1UL<<28)
#define         SREG_2ND_PIN_MUX2_HS3D5                             (1UL<<28)
#define         SREG_2ND_PIN_MUX2_PIO_93                            (1UL<<29)
#define         SREG_2ND_PIN_MUX2_HS3D7                             (1UL<<29)
#define         SREG_2ND_PIN_MUX2_PIO_94                            (1UL<<30)
#define         SREG_2ND_PIN_MUX2_AUDRX1_LRCK                       (1UL<<30)
#define         SREG_2ND_PIN_MUX2_PIO_95                            (1UL<<31)
#define         SREG_2ND_PIN_MUX2_HS8ERRAV                          (1UL<<31)

#define SREG_2ND_PIN_MUX3_REG                                  (PLL_BASE + 0x1CC)
#define         SREG_2ND_PIN_MUX3_PIO_96                            (1UL<<0)
#define         SREG_2ND_PIN_MUX3_PIO_97                            (1UL<<1)
#define         SREG_2ND_PIN_MUX3_PIO_98                            (1UL<<2)
#define         SREG_2ND_PIN_MUX3_PIO_99                            (1UL<<3)
#define         SREG_2ND_PIN_MUX3_PIO_100                           (1UL<<4)
#define         SREG_2ND_PIN_MUX3_PIO_101                           (1UL<<5)
#define         SREG_2ND_PIN_MUX3_PIO_102                           (1UL<<6)
#define         SREG_2ND_PIN_MUX3_PIO_103                           (1UL<<7)
#define         SREG_2ND_PIN_MUX3_PIO_104                           (1UL<<8)
#define         SREG_2ND_PIN_MUX3_PIO_105                           (1UL<<9)
#define         SREG_2ND_PIN_MUX3_PIO_106                           (1UL<<10)
#define         SREG_2ND_PIN_MUX3_INTCLK3                           (1UL<<10)
#define         SREG_2ND_PIN_MUX3_PIO_107                           (1UL<<11)
#define         SREG_2ND_PIN_MUX3_PIO_108                           (1UL<<12)
#define         SREG_2ND_PIN_MUX3_PIO_109                           (1UL<<13)
#define         SREG_2ND_PIN_MUX3_AVCCLK                            (1UL<<13)
#define         SREG_2ND_PIN_MUX3_PIO_110                           (1UL<<14)
#define         SREG_2ND_PIN_MUX3_AVCD00                            (1UL<<14)
#define         SREG_2ND_PIN_MUX3_PIO_111                           (1UL<<15)
#define         SREG_2ND_PIN_MUX3_AVCD01                            (1UL<<15)
#define         SREG_2ND_PIN_MUX3_PIO_112                           (1UL<<16)
#define         SREG_2ND_PIN_MUX3_AVCD02                            (1UL<<16)
#define         SREG_2ND_PIN_MUX3_PIO_113                           (1UL<<17)
#define         SREG_2ND_PIN_MUX3_AVCD03                            (1UL<<17)
#define         SREG_2ND_PIN_MUX3_PIO_114                           (1UL<<18)
#define         SREG_2ND_PIN_MUX3_AVCD04                            (1UL<<18)
#define         SREG_2ND_PIN_MUX3_PIO_115                           (1UL<<19)
#define         SREG_2ND_PIN_MUX3_AVCD05                            (1UL<<19)
#define         SREG_2ND_PIN_MUX3_PIO_116                           (1UL<<20)
#define         SREG_2ND_PIN_MUX3_AVCD06                            (1UL<<20)
#define         SREG_2ND_PIN_MUX3_PIO_117                           (1UL<<21)
#define         SREG_2ND_PIN_MUX3_AVCD07                            (1UL<<21)
#define         SREG_2ND_PIN_MUX3_PIO_118                           (1UL<<22)
#define         SREG_2ND_PIN_MUX3_PIO_119                           (1UL<<23)
#define         SREG_2ND_PIN_MUX3_PIO_120                           (1UL<<24)
#define         SREG_2ND_PIN_MUX3_PIO_121                           (1UL<<25)
#define         SREG_2ND_PIN_MUX3_PIO_122                           (1UL<<26)
#define         SREG_2ND_PIN_MUX3_PIO_123                           (1UL<<27)
#define         SREG_2ND_PIN_MUX3_AUDTX1_OSC                        (1UL<<27)
#define         SREG_2ND_PIN_MUX3_PIO_124                           (1UL<<28)
#define         SREG_2ND_PIN_MUX3_AUDTX1_LRCK                       (1UL<<28)
#define         SREG_2ND_PIN_MUX3_PIO_125                           (1UL<<29)
#define         SREG_2ND_PIN_MUX3_AUDTX1_DEEMP                      (1UL<<29)
#define         SREG_2ND_PIN_MUX3_PIO_126                           (1UL<<30)
#define         SREG_2ND_PIN_MUX3_AUDTX1_DATA                       (1UL<<30)
#define         SREG_2ND_PIN_MUX3_PIO_127                           (1UL<<31)
#define         SREG_2ND_PIN_MUX3_AUDTX1_BITCK                      (1UL<<31)

#define SREG_2ND_PIN_MUX4_REG                                  (PLL_BASE + 0x1D0)
#define         SREG_2ND_PIN_MUX4_PIO_128                           (1UL<<0)
#define         SREG_2ND_PIN_MUX4_AUDRX0_BITCK                      (1UL<<0)
#define         SREG_2ND_PIN_MUX4_PIO_129                           (1UL<<1)
#define         SREG_2ND_PIN_MUX4_AUDRX0_LRCK                       (1UL<<1)
#define         SREG_2ND_PIN_MUX4_PIO_130                           (1UL<<2)
#define         SREG_2ND_PIN_MUX4_AUDRX0_DATA                       (1UL<<2)
#define         SREG_2ND_PIN_MUX4_PIO_131                           (1UL<<3)
#define         SREG_2ND_PIN_MUX4_PIO_132                           (1UL<<4)
#define         SREG_2ND_PIN_MUX4_PIO_133                           (1UL<<5)
#define         SREG_2ND_PIN_MUX4_PIO_134                           (1UL<<6)
#define         SREG_2ND_PIN_MUX4_PIO_135                           (1UL<<7)
#define         SREG_2ND_PIN_MUX4_PIO_136                           (1UL<<8)
#define         SREG_2ND_PIN_MUX4_PIO_137                           (1UL<<9)
#define         SREG_2ND_PIN_MUX4_PIO_138                           (1UL<<10)
#define         SREG_2ND_PIN_MUX4_PIO_139                           (1UL<<11)
#define         SREG_2ND_PIN_MUX4_PIO_140                           (1UL<<12)
#define         SREG_2ND_PIN_MUX4_PIO_141                           (1UL<<13)
#define         SREG_2ND_PIN_MUX4_PIO_142                           (1UL<<14)
#define         SREG_2ND_PIN_MUX4_PIO_143                           (1UL<<15)
#define         SREG_2ND_PIN_MUX4_PIO_144                           (1UL<<16)
#define         SREG_2ND_PIN_MUX4_PIO_145                           (1UL<<17)
#define         SREG_2ND_PIN_MUX4_PIO_146                           (1UL<<18)
#define         SREG_2ND_PIN_MUX4_PIO_147                           (1UL<<19)
#define         SREG_2ND_PIN_MUX4_PIO_148                           (1UL<<20)
#define         SREG_2ND_PIN_MUX4_PIO_149                           (1UL<<21)
#define         SREG_2ND_PIN_MUX4_PIO_150                           (1UL<<22)
#define         SREG_2ND_PIN_MUX4_PIO_151                           (1UL<<23)
#define         SREG_2ND_PIN_MUX4_PIO_152                           (1UL<<24)
#define         SREG_2ND_PIN_MUX4_PIO_153                           (1UL<<25)
#define         SREG_2ND_PIN_MUX4_PIO_154                           (1UL<<26)
#define         SREG_2ND_PIN_MUX4_PIO_155                           (1UL<<27)
#define         SREG_2ND_PIN_MUX4_PIO_156                           (1UL<<28)
#define         SREG_2ND_PIN_MUX4_PIO_157                           (1UL<<29)
#define         SREG_2ND_PIN_MUX4_PIO_158                           (1UL<<30)
#define         SREG_2ND_PIN_MUX4_PIO_159                           (1UL<<31)

#define SREG_2ND_PIN_MUX5_REG                                  (PLL_BASE + 0x1D4)
#define         SREG_2ND_PIN_MUX5_PIO_160                           (1UL<<0)
#define         SREG_2ND_PIN_MUX5_PIO_161                           (1UL<<1)
#define         SREG_2ND_PIN_MUX5_PIO_162                           (1UL<<2)
#define         SREG_2ND_PIN_MUX5_PIO_163                           (1UL<<3)
#define         SREG_2ND_PIN_MUX5_PIO_164                           (1UL<<4)
#define         SREG_2ND_PIN_MUX5_PIO_165                           (1UL<<5)
#define         SREG_2ND_PIN_MUX5_PIO_166                           (1UL<<6)
#define         SREG_2ND_PIN_MUX5_PIO_167                           (1UL<<7)
#define         SREG_2ND_PIN_MUX5_PIO_168                           (1UL<<8)
#define         SREG_2ND_PIN_MUX5_PIO_169                           (1UL<<9)
#define         SREG_2ND_PIN_MUX5_PIO_170                           (1UL<<10)
#define         SREG_2ND_PIN_MUX5_PIO_171                           (1UL<<11)
#define         SREG_2ND_PIN_MUX5_PIO_172                           (1UL<<12)
#define         SREG_2ND_PIN_MUX5_PIO_173                           (1UL<<13)
#define         SREG_2ND_PIN_MUX5_PIO_174                           (1UL<<14)
#define         SREG_2ND_PIN_MUX5_PIO_175                           (1UL<<15)
#define         SREG_2ND_PIN_MUX5_PIO_176                           (1UL<<16)
#define         SREG_2ND_PIN_MUX5_PIO_177                           (1UL<<17)
#define         SREG_2ND_PIN_MUX5_PIO_178                           (1UL<<18)
#define         SREG_2ND_PIN_MUX5_PIO_179                           (1UL<<19)
#define         SREG_2ND_PIN_MUX5_PIO_180                           (1UL<<20)
#define         SREG_2ND_PIN_MUX5_PIO_181                           (1UL<<21)
#define         SREG_2ND_PIN_MUX5_PIO_182                           (1UL<<22)
#define         SREG_2ND_PIN_MUX5_PIO_183                           (1UL<<23)
#define         SREG_2ND_PIN_MUX5_PIO_184                           (1UL<<24)
#define         SREG_2ND_PIN_MUX5_PIO_185                           (1UL<<25)
#define         SREG_2ND_PIN_MUX5_PIO_186                           (1UL<<26)
#define         SREG_2ND_PIN_MUX5_PIO_187                           (1UL<<27)
#define         SREG_2ND_PIN_MUX5_PIO_188                           (1UL<<28)
#define         SREG_2ND_PIN_MUX5_PIO_189                           (1UL<<29)
#define         SREG_2ND_PIN_MUX5_PIO_190                           (1UL<<30)
#define         SREG_2ND_PIN_MUX5_PIO_191                           (1UL<<31)

#define PLL_PIN_ALT_FUNC_REG                                   (PLL_BASE + 0x110)
#define     PLL_PIN_ALT_FUNC_AFE_DAA_SEL_MASK                      0x00000001
#define     PLL_PIN_ALT_FUNC_AFE_DAA_SEL_SHIFT                            0
#define         PLL_PIN_ALT_FUNC_DAA_SEL                             (1UL<<0)
#define         PLL_PIN_ALT_FUNC_AFE_SEL                             (0UL<<0)
#define     PLL_PIN_ALT_FUNC_UART2_SEL_MASK                        0x00000030
#define     PLL_PIN_ALT_FUNC_UART2_SEL_SHIFT                              4
#define         PLL_PIN_ALT_FUNC_UART2_PIO_04_03_PINS                (0UL<<4)
#define         PLL_PIN_ALT_FUNC_UART2_PIO_71_72_PINS                (1UL<<4)
#define         PLL_PIN_ALT_FUNC_UART2_PIO_11_73_PINS                (2UL<<4)
#define         PLL_PIN_ALT_FUNC_UART2_PIO_114_115_PINS              (3UL<<4)
#define     PLL_PIN_ALT_FUNC_AVC_PINS_MASK                         0x00000080
#define     PLL_PIN_ALT_FUNC_AVC_PINS_SHIFT                               7
#define         PLL_PIN_ALT_FUNC_AVC_PRIMARY                         (0UL<<7)
#define         PLL_PIN_ALT_FUNC_AVC_ALTERNATE                       (1UL<<7)
#define     PLL_PIN_ALT_FUNC_SMC0_PIN_MASK                         0x00000100
#define     PLL_PIN_ALT_FUNC_SMC0_PIN_SHIFT                               8
#define     PLL_PIN_ALT_FUNC_SYNC_SERIAL_PIN_MASK                  0x00000200
#define     PLL_PIN_ALT_FUNC_SYNC_SERIAL_PIN_SHIFT                        9
#define     PLL_PIN_ALT_FUNC_HS8_PINS_MASK                         0x00000400
#define     PLL_PIN_ALT_FUNC_HS8_PINS_SHIFT                              10
#define         PLL_PIN_ALT_FUNC_HS8_PRIMARY_IF_USED                (0UL<<10)
#define         PLL_PIN_ALT_FUNC_HS8_ALTERNATE                      (1UL<<10)
#define     PLL_PIN_ALT_FUNC_AUDTX0BITCK_MASK                      0x00000800
#define     PLL_PIN_ALT_FUNC_AUDTX0BITCK_SHIFT                            11
#define         PLL_PIN_ALT_FUNC_AUDTX0BITCK_NOT_PIO041             (0UL<<11)
#define         PLL_PIN_ALT_FUNC_AUDTX0BITCK_USES_PIO041            (1UL<<11)
#define     PLL_PIN_ALT_FUNC_AUDTX1BITCK_MASK                      0x00001000
#define     PLL_PIN_ALT_FUNC_AUDTX1BITCK_SHIFT                            12
#define         PLL_PIN_ALT_FUNC_AUDTX1BITCK_NOT_PIO125             (0UL<<12)
#define         PLL_PIN_ALT_FUNC_AUDTX1BITCK_USES_PIO125            (1UL<<12)
#define     PLL_PIN_ALT_FUNC_REMOD_DEBUG_MASK                      0x00200000
#define     PLL_PIN_ALT_FUNC_REMOD_DEBUG_SHIFT                           21
#define         PLL_PIN_ALT_FUNC_REMOD_DEBUG_DISABLE                (0UL<<21)
#define         PLL_PIN_ALT_FUNC_REMOD_DEBUG_ENABLE                 (1UL<<21)
#define     PLL_PIN_ALT_FUNC_IO_RW_MASK                            0x10000000
#define     PLL_PIN_ALT_FUNC_IO_RW_SHIFT                                 28
#define         PLL_PIN_ALT_FUNC_IO_RW_NORMAL                       (0UL<<28)
#define         PLL_PIN_ALT_FUNC_IO_RW_PIO_54_53                    (1UL<<28)
#define     PLL_PIN_ALT_FUNC_PCI_REQGNT1_MASK                      0x20000000
#define     PLL_PIN_ALT_FUNC_PCI_REQGNT1_SHIFT                           29
#define         PLL_PIN_ALT_FUNC_PCI_REQGNT1_NORMAL                 (0UL<<29)
#define         PLL_PIN_ALT_FUNC_PCI_REQGNT1_PIO_7_6                (1UL<<29)

/************************************/
/* Function killer status register  */
/************************************/
#if ISTRINITYREVA 
#define FUNC_STATUS_REG                                          (SREGS_BASE + 0x140)
#define     FUNC_STATUS_FULL_QLT_DISABLE_MASK                    0x00002000
#define     FUNC_STATUS_FULL_QLT_DISABLE_SHIFT                   13
#define      FUNC_STATUS_FULL_QLT_DISABLED                       (1UL<<13)
#define      FUNC_STATUS_FULL_QLT_ENABLED                        (0UL<<13)
#define     FUNC_STATUS_HDMI_DISABLE_MASK                        0x00004000
#define     FUNC_STATUS_HDMI_DISABLE_SHIFT                       14
#define      FUNC_STATUS_HDMI_DISABLED                           (1UL<<14)
#define      FUNC_STATUS_HDMI_ENABLED                            (0UL<<14)
#define     FUNC_STATUS_HDCP_DISABLE_MASK                        0x00008000
#define     FUNC_STATUS_HDCP_DISABLE_SHIFT                       15
#define      FUNC_STATUS_HDCP_DISABLED                           (1UL<<15)
#define      FUNC_STATUS_HDCP_ENABLED                            (0UL<<15)
#define     FUNC_STATUS_MACROVISION_DISABLE_MASK                 0x00400000
#define     FUNC_STATUS_MACROVISION_DISABLE_SHIFT                22
#define      FUNC_STATUS_MACROVISION_DISABLED                    (1UL<<22)
#define      FUNC_STATUS_MACROVISION_ENABLED                     (0UL<<22)
#else
#define FUNC_STATUS_REG                                          (SREGS_BASE + 0x148)
#define     FUNC_STATUS_FULL_QLT_DISABLE_MASK                    0x00000800
#define     FUNC_STATUS_FULL_QLT_DISABLE_SHIFT                   11
#define      FUNC_STATUS_FULL_QLT_DISABLED                       (1UL<<11)
#define      FUNC_STATUS_FULL_QLT_ENABLED                        (0UL<<11)
#define     FUNC_STATUS_HDCP_DISABLE_MASK                        0x00001000
#define     FUNC_STATUS_HDCP_DISABLE_SHIFT                       12
#define      FUNC_STATUS_HDCP_DISABLED                           (1UL<<12)
#define      FUNC_STATUS_HDCP_ENABLED                            (0UL<<12)
#define     FUNC_STATUS_BTSC_DISABLE_MASK                        0x00002000
#define     FUNC_STATUS_BTSC_DISABLE_SHIFT                       13
#define      FUNC_STATUS_BTSC_DISABLED                           (1UL<<13)
#define      FUNC_STATUS_BTSC_ENABLED                            (0UL<<13)
#define     FUNC_STATUS_NDSCA_DISABLE_MASK                       0x00004000
#define     FUNC_STATUS_NDSCA_DISABLE_SHIFT                      14
#define      FUNC_STATUS_NDSCA_DISABLED                          (1UL<<14)
#define      FUNC_STATUS_NDSCA_ENABLED                           (0UL<<14)
#define     FUNC_STATUS_MACROVISION_DISABLE_MASK                 0x00008000
#define     FUNC_STATUS_MACROVISION_DISABLE_SHIFT                15
#define      FUNC_STATUS_MACROVISION_DISABLED                    (1UL<<15)
#define      FUNC_STATUS_MACROVISION_ENABLED                     (0UL<<15)
#endif


/************************/
/* Interrupt Controller */
/************************/

#define ITC_BASE       (ASX0_BASE + 0x50000)
#define ITC_BANK_SIZE  0x20
#define NUM_ITC_BANKS  2

#define ITC_INTDEST_REG(x)    (ITC_BASE + (x)*ITC_BANK_SIZE + 0x00)
#define ITC_INTENABLE_REG(x)  (ITC_BASE + (x)*ITC_BANK_SIZE + 0x04)
#define ITC_INTRIRQ_REG(x)    (ITC_BASE + (x)*ITC_BANK_SIZE + 0x08)
#define ITC_INTRFIQ_REG(x)    (ITC_BASE + (x)*ITC_BANK_SIZE + 0x0C)
#define ITC_INTSTATCLR_REG(x) (ITC_BASE + (x)*ITC_BANK_SIZE + 0x10)
#define ITC_INTSTATSET_REG(x) (ITC_BASE + (x)*ITC_BANK_SIZE + 0x14)


/* ITC0 status register */

#define ITC_UART0                 0x00000001
#define ITC_UART0_POS                   0
#define ITC_UART0_PIC                (PIC_0)
#define ITC_UART1                 0x00000002
#define ITC_UART1_POS                   1
#define ITC_UART1_PIC                (PIC_0)
#define ITC_UART2                 0x00000004
#define ITC_UART2_POS                   2
#define ITC_UART2_PIC                (PIC_0)
#define ITC_SMARTCARD0            0x00000008
#define ITC_SMARTCARD0_POS              3
#define ITC_SMARTCARD0_PIC           (PIC_0)
#define ITC_SMARTCARD1            0x00000010
#define ITC_SMARTCARD1_POS              4
#define ITC_SMARTCARD1_PIC           (PIC_0)
#define ITC_SMARTCARD2            0x00000020
#define ITC_SMARTCARD2_POS              5
#define ITC_SMARTCARD2_PIC           (PIC_0)
#define ITC_I2C0                  0x00000040
#define ITC_I2C0_POS                    6
#define ITC_I2C0_PIC                 (PIC_0)
#define ITC_I2C1                  0x00000080
#define ITC_I2C1_POS                    7
#define ITC_I2C1_PIC                 (PIC_0)
#define ITC_SYNCSERIAL            0x00000100
#define ITC_SYNCSERIAL_POS              8
#define ITC_SYNCSERIAL_PIC           (PIC_0)
#define ITC_IR0                   0x00000200
#define ITC_IR0_POS                     9
#define ITC_IR0_PIC                  (PIC_0)
#define ITC_IR1                   0x00000400
#define ITC_IR1_POS                    10
#define ITC_IR1_PIC                  (PIC_0)
#define ITC_PULSETIMER0           0x00000800
#define ITC_PULSETIMER0_POS            11
#define ITC_PULSETIMER0_PIC          (PIC_0)
#define ITC_PULSETIMER1           0x00001000
#define ITC_PULSETIMER1_POS            12
#define ITC_PULSETIMER1_PIC          (PIC_0)
#define ITC_USB                   0x00002000
#define ITC_USB_POS                    13
#define ITC_USB_PIC                  (PIC_0)
#define ITC_GPIO                  0x00004000
#define ITC_GPIO_POS                   14
#define ITC_GPIO_PIC                 (PIC_0)
#define ITC_PWM                   0x00008000
#define ITC_PWM_POS                    15
#define ITC_PWM_PIC                  (PIC_0)
#define ITC_HSUART0               0x00040000
#define ITC_HSUART0_POS                18
#define ITC_HSUART0_PIC              (PIC_0)
#if !(ISTRINITYREVA)
#define ITC_I2C2                  0x00080000
#define ITC_I2C2_POS                   19
#define ITC_I2C2_PIC                 (PIC_0)
#endif

/* ITC1 status register */

#define ITC_DBGCOMMTX             0x00000001
#define ITC_DBGCOMMTX_POS               0
#define ITC_DBGCOMMTX_PIC            (PIC_1)
#define ITC_DBGCOMMRX             0x00000002
#define ITC_DBGCOMMRX_POS               1
#define ITC_DBGCOMMRX_PIC            (PIC_1)
#define ITC_CRYPTO                0x00000004
#define ITC_CRYPTO_POS                  2
#define ITC_CRYPTO_PIC               (PIC_1)
#define ITC_ATAPI                 0x00000008
#define ITC_ATAPI_POS                   3
#define ITC_ATAPI_PIC                (PIC_1)
#define ITC_DMA                   0x00000010
#define ITC_DMA_POS                     4
#define ITC_DMA_PIC                  (PIC_1)
#define ITC_PCI                   0x00000020
#define ITC_PCI_POS                     5
#define ITC_PCI_PIC                  (PIC_1)
#define ITC_DVT                   0x00000040
#define ITC_DVT_POS                     6
#define ITC_DVT_PIC                  (PIC_1)
#define ITC_TIMER                 0x00000080
#define ITC_TIMER_POS                   7
#define ITC_TIMER_PIC                (PIC_1)
#define ITC_AFE                   0x00000100
#define ITC_AFE_POS                     8
#define ITC_AFE_PIC                  (PIC_1)
#define ITC_DAA                   0x00000200
#define ITC_DAA_POS                     9
#define ITC_DAA_PIC                  (PIC_1)
#define ITC_SATA                  0x00000400
#define ITC_SATA_POS                   10
#define ITC_SATA_PIC                 (PIC_1)
#define ITC_MCX                   0x00004000
#define ITC_MCX_POS                    14
#define ITC_MCX_PIC                  (PIC_1)
#define ITC_IMP                   0x00008000
#define ITC_IMP_POS                    15
#define ITC_IMP_PIC                  (PIC_1)
#define ITC_HDCP                  0x00010000
#define ITC_HDCP_POS                   16
#define ITC_HDCP_PIC                 (PIC_1)
#define ITC_TSS                   0x00020000
#define ITC_TSS_POS                    17
#define ITC_TSS_PIC                  (PIC_1)
#define ITC_GXA                   0x00040000
#define ITC_GXA_POS                    18
#define ITC_GXA_PIC                  (PIC_1)
#define ITC_DEINT                 0x00080000
#define ITC_DEINT_POS                  19
#define ITC_DEINT_PIC                (PIC_1)
#define ITC_DRM0                  0x00100000
#define ITC_DRM0_POS                   20
#define ITC_DRM0_PIC                 (PIC_1)
#define ITC_DRM1                  0x00200000
#define ITC_DRM1_POS                   21
#define ITC_DRM1_PIC                 (PIC_1)
#define ITC_SSP                   0x00400000
#define ITC_SSP_POS                    22
#define ITC_SSP_PIC                  (PIC_1)
#define ITC_ICAM0                 0x00800000
#define ITC_ICAM0_POS                  23
#define ITC_ICAM0_PIC                (PIC_1)
#define ITC_ICAM1                 0x01000000
#define ITC_ICAM1_POS                  24
#define ITC_ICAM1_PIC                (PIC_1)
#define ITC_TSP0                  0x02000000
#define ITC_TSP0_POS                   25
#define ITC_TSP0_PIC                 (PIC_1)
#define ITC_TSP1                  0x04000000
#define ITC_TSP1_POS                   26
#define ITC_TSP1_PIC                 (PIC_1)
#define ITC_TSP2                  0x08000000
#define ITC_TSP2_POS                   27
#define ITC_TSP2_PIC                 (PIC_1)
#define ITC_TSP3                  0x10000000
#define ITC_TSP3_POS                   28
#define ITC_TSP3_PIC                 (PIC_1)
#define ITC_AMP                   0x20000000
#define ITC_AMP_POS                    29
#define ITC_AMP_PIC                  (PIC_1)
#define ITC_APP                   0x40000000
#define ITC_APP_POS                    30
#define ITC_APP_PIC                  (PIC_1)
#define ITC_PVC                   0x80000000
#define ITC_PVC_POS                    31
#define ITC_PVC_PIC                  (PIC_1)


/**************************************/
/* IR (Infrared) Receive and Transmit */
/**************************************/

#define IRD_BASE            (ASX0_BASE + 0x60000)

/**************************************************************************/
/* Note::: there is a second instantiation configured as transmit-only    */
/* located at ASX0_BASE + 0x61100.                                        */
/**************************************************************************/

#define IRD_BANK_SIZE 0x00001000
#define NUM_IRD_BANKS 2

/*******************************************************************************
 *
 *     IRD_CONTROL_REG                                       (IRD_BASE + 0x00)
 *     IRD_TX_CLK_CONTROL_REG                                (IRD_BASE + 0x04)
 *     IRD_RX_CLK_CONTROL_REG                                (IRD_BASE + 0x08)
 *     IRD_TX_CARRIER_REG                                    (IRD_BASE + 0x0C)
 *     IRD_STATUS_REG                                        (IRD_BASE + 0x10)
 *     IRD_INT_ENABLE_REG                                    (IRD_BASE + 0x14)
 *     IRD_LOWPASS_FILTER_REG                                (IRD_BASE + 0x18)
 *     IRD_TEST_CONTROL_REG                                  (IRD_BASE + 0x20)
 *     IRD_TEST_TXCLK_REG                                    (IRD_BASE + 0x24)
 *     IRD_TEST_RXCLK_REG                                    (IRD_BASE + 0x28)
 *     IRD_DATA_BASE                                         (IRD_BASE + 0x40)
 *
 ******************************************************************************/

#define IRD_CONTROL_REG                                      (IRD_BASE + 0x00)
#define     IRD_CONTROL_WINDOW_CTRL_MASK                         0x00000003
#define     IRD_CONTROL_WINDOW_CTRL_SHIFT                               0
#define     IRD_CONTROL_EDGE_CTRL_MASK                           0x0000000C
#define     IRD_CONTROL_EDGE_CTRL_SHIFT                                 2
#define     IRD_CONTROL_ENBL_DEMOD_MASK                          0x00000010
#define     IRD_CONTROL_ENBL_DEMOD_SHIFT                                4
#define     IRD_CONTROL_ENBL_MOD_MASK                            0x00000020
#define     IRD_CONTROL_ENBL_MOD_SHIFT                                  5
#define     IRD_CONTROL_ENBL_RXFIFO_MASK                         0x00000040
#define     IRD_CONTROL_ENBL_RXFIFO_SHIFT                               6
#define     IRD_CONTROL_ENBL_TXFIFO_MASK                         0x00000080
#define     IRD_CONTROL_ENBL_TXFIFO_SHIFT                               7
#define     IRD_CONTROL_ENBL_RX_MASK                             0x00000100
#define     IRD_CONTROL_ENBL_RX_SHIFT                                   8
#define     IRD_CONTROL_ENBL_TX_MASK                             0x00000200
#define     IRD_CONTROL_ENBL_TX_SHIFT                                   9
#define     IRD_CONTROL_RXINT_CTRL_MASK                          0x00000400
#define     IRD_CONTROL_RXINT_CTRL_SHIFT                               10
#define     IRD_CONTROL_TXINT_CTRL_MASK                          0x00000800
#define     IRD_CONTROL_TXINT_CTRL_SHIFT                               11
#define     IRD_CONTROL_CARRIER_POLARITY_MASK                    0x00001000
#define     IRD_CONTROL_CARRIER_POLARITY_SHIFT                         12
#define     IRD_CONTROL_LOOPBACK_MASK                            0x00002000
#define     IRD_CONTROL_LOOPBACK_SHIFT                                 13
#define     IRD_CONTROL_OVERFLOW_COUNT_DISABLE_MASK              0x00004000
#define     IRD_CONTROL_OVERFLOW_OUNT_DISABLE_SHIFT                    14
#define IRD_TX_CLK_CONTROL_REG                               (IRD_BASE + 0x04)
#define IRD_RX_CLK_CONTROL_REG                               (IRD_BASE + 0x08)
#define IRD_TX_CARRIER_REG                                   (IRD_BASE + 0x0C)
#define IRD_STATUS_REG                                       (IRD_BASE + 0x10)
#define     IRD_STATUS_RXTIMEOUT_MASK                            0x00000001
#define     IRD_STATUS_RXTIMEOUT_SHIFT                                  0
#define     IRD_STATUS_RXOVERRUN_MASK                            0x00000002
#define     IRD_STATUS_RXOVERRUN_SHIFT                                  1
#define     IRD_STATUS_RXBUSY_MASK                               0x00000004
#define     IRD_STATUS_RXBUSY_SHIFT                                     2
#define     IRD_STATUS_TRBUSY_MASK                               0x00000008
#define     IRD_STATUS_TRBUSY_SHIFT                                     3
#define     IRD_STATUS_RXFIFO_REQ_MASK                           0x00000010
#define     IRD_STATUS_RXFIFO_REQ_SHIFT                                 4
#define     IRD_STATUS_TXFIFO_REQ_MASK                           0x00000020
#define     IRD_STATUS_TXFIFO_REQ_SHIFT                                 5
#define IRD_INT_ENABLE_REG                                   (IRD_BASE + 0x14)
#define     IRD_INT_ENABLE_RXPULSE_WIDTH_TIMEOUT_MASK            0x00000001
#define     IRD_INT_ENABLE_RXPULSE_WIDTH_TIMEOUT_SHIFT                  0
#define     IRD_INT_ENABLE_RXFIFO_OVERRUN_MASK                   0x00000002
#define     IRD_INT_ENABLE_RXFIFO_OVERRUN_SHIFT                         1
#define     IRD_INT_ENABLE_RXFIFO_MASK                           0x00000010
#define     IRD_INT_ENABLE_RXFIFO_SHIFT                                 4
#define     IRD_INT_ENABLE_TXFIFO_MASK                           0x00000020
#define     IRD_INT_ENABLE_TXFIFO_SHIFT                                 5
#define IRD_LOWPASS_FILTER_REG                               (IRD_BASE + 0x18)
#define IRD_TEST_CONTROL_REG                                 (IRD_BASE + 0x20)
#define IRD_TEST_TXCLK_REG                                   (IRD_BASE + 0x24)
#define IRD_TEST_RXCLK_REG                                   (IRD_BASE + 0x28)
#define IRD_DATA_BASE                                        (IRD_BASE + 0x40)

/* Macros allowing access to registers in different IRD instances */
#define IRD_CONTROL_REG_ADDR(iBank)          (IRD_CONTROL_REG        + (iBank)*IRD_BANK_SIZE)
#define IRD_TX_CLK_CONTROL_REG_ADDR(iBank)   (IRD_TX_CLK_CONTROL_REG + (iBank)*IRD_BANK_SIZE)
#define IRD_RX_CLK_CONTROL_REG_ADDR(iBank)   (IRD_RX_CLK_CONTROL_REG + (iBank)*IRD_BANK_SIZE)
#define IRD_TX_CARRIER_REG_ADDR(iBank)       (IRD_TX_CARRIER_REG     + (iBank)*IRD_BANK_SIZE)
#define IRD_STATUS_REG_ADDR(iBank)           (IRD_STATUS_REG         + (iBank)*IRD_BANK_SIZE)
#define IRD_INT_ENABLE_REG_ADDR(iBank)       (IRD_INT_ENABLE_REG     + (iBank)*IRD_BANK_SIZE)
#define IRD_LOWPASS_FILTER_REG_ADDR(iBank)   (IRD_LOWPASS_FILTER_REG + (iBank)*IRD_BANK_SIZE)
#define IRD_TEST_CONTROL_REG_ADDR(iBank)     (IRD_TEST_CONTROL_REG   + (iBank)*IRD_BANK_SIZE)
#define IRD_TEST_TXCLK_REG_ADDR(iBank)       (IRD_TEST_TXCLK_REG     + (iBank)*IRD_BANK_SIZE)
#define IRD_TEST_RXCLK_REG_ADDR(iBank)       (IRD_TEST_RXCLK_REG     + (iBank)*IRD_BANK_SIZE)
#define IRD_DATA_BASE_ADDR(iBank)            (IRD_DATA_BASE          + (iBank)*IRD_BANK_SIZE)

/* For WindowCtrl */
#define IRD_WINDOW_33 0
#define IRD_WINDOW_34 1
#define IRD_WINDOW_43 2
#define IRD_WINDOW_44 3

/* For EdgeCtrl */
#define IRD_EDGE_DISABLED 0
#define IRD_EDGE_FALLING  1
#define IRD_EDGE_RISING   2
#define IRD_EDGE_ANY      3

/* For TxIntCtrl */
#define IRD_TXINT_HALF_FULL 0
#define IRD_TXINT_NOT_BUSY  1

/* For RxIntCtrl */
#define IRD_RXINT_HALF_FULL 0
#define IRD_RXINT_NOT_EMPTY 1

/* Absolute values for writing the whole register at once */
#define IRD_EDGE_CTRL_SHIFT 2
#define IRD_EDGE_CTRL_MASK  0x00000006
#define IRD_ENABLE_DEMOD    0x00000010
#define IRD_ENABLE_MOD      0x00000020
#define IRD_ENABLE_RX_FIFO  0x00000040
#define IRD_ENABLE_TX_FIFO  0x00000080
#define IRD_ENABLE_RX       0x00000100
#define IRD_ENABLE_TX       0x00000200
#define IRD_RX_INT_CTRL     0x00000400
#define IRD_TX_INT_CTRL     0x00000800
#define IRD_CARRIER_POL     0x00001000
#define IRD_LOOPBACK        0x00002000

/* Absolute values for writing the whole register at once */
#define IRD_RX_TIMEOUT 0x00000001
#define IRD_RX_OVERRUN 0x00000002
#define IRD_RX_BUSY    0x00000004
#define IRD_TX_BUSY    0x00000008
#define IRD_RX_EMPTY   0x00000010
#define IRD_TX_FULL    0x00000020

/* Absolute values for writing the whole register at once */
#define IRD_INT_PLSTIMEOUT 0x00000001
#define IRD_INT_OVERRUN    0x00000002
#define IRD_INT_RX_FIFO    0x00000010
#define IRD_INT_TX_FIFO    0x00000020

#define IRD_FILTER_DISABLE 0

/* Absolute values for writing the whole register at once */
#define IRD_DATA_MASK  0x0000FFFF
#define IRD_BIT_LEVEL  0x00010000
#define IRD_DATA_AVAIL 0x00020000

/***************/
/* Pulse Timer */
/***************/

#define PLS_BASE            (ASX0_BASE + 0xA0000)
#define PLS_BANK_SIZE       0x1000
#define NUM_PLS_BANKS       2

/*******************************************************************************
 *
 *     PLS_CONTROL_REG                                       (PLS_BASE + 0x00)
 *     PLS_FILTER_CLK_DIV_REG                                (PLS_BASE + 0x04)
 *     PLS_PULSE_TIMER_DIV_REG                               (PLS_BASE + 0x08)
 *     PLS_STATUS_REG                                        (PLS_BASE + 0x0C)
 *     PLS_FIFO_DATA_REG                                     (PLS_BASE + 0x10)
 *
 ******************************************************************************/

#define PLS_CONTROL_REG                                      (PLS_BASE + 0x00)
#define     PLS_CONTROL_ENABLE_MASK                               0x00000001
#define     PLS_CONTROL_ENABLE_SHIFT                                     0
#define     PLS_CONTROL_FIFO_INT_CNTL_MASK                        0x00000002
#define     PLS_CONTROL_FIFO_INT_CNTL_SHIFT                              1
#define     PLS_CONTROL_EDGE_CNTL_MASK                            0x0000000C
#define     PLS_CONTROL_EDGE_CNTL_SHIFT                                  2
#define     PLS_CONTROL_FIFO_INT_ENABLE_MASK                      0x00000010
#define     PLS_CONTROL_FIFO_INT_ENABLE_SHIFT                            4
#define     PLS_CONTROL_OVERRUN_INT_ENABLE_MASK                   0x00000020
#define     PLS_CONTROL_OVERRUN_INT_ENABLE_SHIFT                         5
#define     PLS_CONTROL_TIMEOUT_INT_ENABLE_MASK                   0x00000040
#define     PLS_CONTROL_TIMEOUT_INT_ENABLE_SHIFT                         6
#define PLS_FILTER_CLK_DIV_REG                               (PLS_BASE + 0x04)
#define PLS_PULSE_TIMER_DIV_REG                              (PLS_BASE + 0x08)
#define PLS_STATUS_REG                                       (PLS_BASE + 0x0C)
#define     PLS_STATUS_FIFO_SERVICE_MASK                          0x00000001
#define     PLS_STATUS_FIFO_SERVICE_SHIFT                                0
#define     PLS_STATUS_FIFO_OVERRUN_MASK                          0x00000002
#define     PLS_STATUS_FIFO_OVERRUN_SHIFT                                1
#define     PLS_STATUS_TIMEOUT_MASK                               0x00000004
#define     PLS_STATUS_TIMEOUT_SHIFT                                     2
#define     PLS_STATUS_BUSY_MASK                                  0x00000008
#define     PLS_STATUS_BUSY_SHIFT                                        3
#define PLS_FIFO_DATA_REG                                    (PLS_BASE + 0x10)

/* Macros allowing access to registers in different PLS instances */
#define PLS_CONTROL_REG_ADDR(iBank)          (PLS_CONTROL_REG         + (iBank)*PLS_BANK_SIZE)
#define PLS_FILTER_CLK_DIV_REG_ADDR(iBank)   (PLS_FILTER_CLK_DIV_REG  + (iBank)*PLS_BANK_SIZE)
#define PLS_PULSE_TIMER_DIV_REG_ADDR(iBank)  (PLS_PULSE_TIMER_DIV_REG + (iBank)*PLS_BANK_SIZE)
#define PLS_STATUS_REG_ADDR(iBank)           (PLS_STATUS_REG          + (iBank)*PLS_BANK_SIZE)
#define PLS_FIFO_DATA_REG_ADDR(iBank)        (PLS_FIFO_DATA_REG       + (iBank)*PLS_BANK_SIZE)

#define PLS_FIFO_INT_HALF       0
#define PLS_FIFO_INT_NOT_EMPTY  1

#define PLS_EDGE_DISABLE        0x00
#define PLS_EDGE_FALLING        0x01
#define PLS_EDGE_RISING         0x02
#define PLS_EDGE_EITHER         0x03

/* Absolute values for writing the whole register at once */
#define PLS_DATA_MASK  0x0000FFFF
#define PLS_BIT_LEVEL  0x00010000
#define PLS_DATA_AVAIL 0x00020000

/**********************/
/* General Purpose IO */
/**********************/
#define GPI_BASE            (ASX0_BASE + 0x70000)
#define GPI_BANK_SIZE       0x40
#define NUM_GPI_BANKS       6
#define NUM_OF_GPIO         96
#define GPI_BASE_UNIT(n)    (GPI_BASE + GPI_BANK_SIZE*(n))

#define GPI_READ_REG         (GPI_BASE + 0x00)
#define GPI_DRIVE_HIGH_REG   (GPI_BASE + 0x04)
#define GPI_DRIVE_LOW_REG    (GPI_BASE + 0x08)
#define GPI_DRIVE_OFF_REG    (GPI_BASE + 0x0C)
#define GPI_INT_REG          (GPI_BASE + 0x10)
#define GPI_INT_ENABLE_REG   (GPI_BASE + 0x14)
#define GPI_POS_EDGE_REG     (GPI_BASE + 0x18)
#define GPI_NEG_EDGE_REG     (GPI_BASE + 0x1C)
#define GPI_LEVEL_REG        (GPI_BASE + 0x20)

/* Useful GPIO access macros */
#define POS_EDGE 1
#define NEG_EDGE 2
#define BOTH_EDGES (POS_EDGE | NEG_EDGE)
#define HIGH_LEVEL 4
#define LOW_LEVEL 5

#define MAKE_GPIO_INPUT_BANK(b, x)   *(LPREG)(GPI_DRIVE_OFF_REG + ((b)*GPI_BANK_SIZE)) |= (1<<(x))
#define DRIVE_GPIO_HIGH_BANK(b, x)   *(LPREG)(GPI_DRIVE_HIGH_REG + ((b)*GPI_BANK_SIZE)) = (1<<(x))
#define DRIVE_GPIO_LOW_BANK(b, x)    *(LPREG)(GPI_DRIVE_LOW_REG + ((b)*GPI_BANK_SIZE)) = (1<<(x))

#define READ_GPIO_INPUT_BANK(b)      *(LPREG)(GPI_DRIVE_OFF_REG + ((b)*GPI_BANK_SIZE))
#define READ_GPIO_HIGH_BANK(b)       *(LPREG)(GPI_DRIVE_HIGH_REG + ((b)*GPI_BANK_SIZE))
#define READ_GPIO_LOW_BANK(b)        *(LPREG)(GPI_DRIVE_LOW_REG + ((b)*GPI_BANK_SIZE))
#define SET_GPIO_PIN_BANK(b, x, y)                                                          \
                           if(y)                                                            \
                             *(LPREG)(GPI_DRIVE_HIGH_REG + ((b)*GPI_BANK_SIZE)) = (1<<(x)); \
                           else                                                             \
                             *(LPREG)(GPI_DRIVE_LOW_REG + ((b)*GPI_BANK_SIZE)) = (1<<(x));

#define GET_GPIO_PIN_BANK(b, x)      (*(LPREG)(GPI_READ_REG + ((b)*GPI_BANK_SIZE)) >> x) & 0x1

#if ENABLE_LINUX_KERNEL_CODE
#define SET_GPIO_INT_EDGE_BANK(b, x, y)                                                          \
                                 {                                                               \
                                   spinlock_t CritSecLock = SPIN_LOCK_UNLOCKED;                  \
                                   LPREG        lpEdgeReg;                                       \
                                                                                                 \
                                   spin_lock_irq(CritSecLock);                                   \
                                                                                                 \
                                   lpEdgeReg = (LPREG)(GPI_POS_EDGE_REG + ((b)*GPI_BANK_SIZE));  \
                                   if((y) & POS_EDGE)                                            \
                                     *lpEdgeReg = *lpEdgeReg | (1<<(x));                         \
                                   else                                                          \
                                     *lpEdgeReg = *lpEdgeReg & ~(1<<(x));                        \
                                                                                                 \
                                   lpEdgeReg = (LPREG)(GPI_NEG_EDGE_REG + ((b)*GPI_BANK_SIZE));  \
                                   if((y) & NEG_EDGE)                                            \
                                     *lpEdgeReg = *lpEdgeReg | (1<<(x));                         \
                                   else                                                          \
                                     *lpEdgeReg = *lpEdgeReg & ~(1<<(x));                        \
                                                                                                 \
                                    spin_unlock_irq(CritSecLock);                                \
                                 }

#else /* #if !ENABLE_LINUX_KERNEL_CODE */
#define SET_GPIO_INT_EDGE_BANK(b, x, y)                                                          \
                                 {                                                               \
                                   CNXT_CRIT_STATE ksg;                                                     \
                                   LPREG        lpEdgeReg;                                       \
                                                                                                 \
                                   cnxt_kal_critsec_begin (&ksg);                                 \
                                                                                                 \
                                   lpEdgeReg = (LPREG)(GPI_POS_EDGE_REG + ((b)*GPI_BANK_SIZE));  \
                                   if((y) & POS_EDGE)                                            \
                                     *lpEdgeReg = *lpEdgeReg | (1<<(x));                         \
                                   else                                                          \
                                     *lpEdgeReg = *lpEdgeReg & ~(1<<(x));                        \
                                                                                                 \
                                   lpEdgeReg = (LPREG)(GPI_NEG_EDGE_REG + ((b)*GPI_BANK_SIZE));  \
                                   if((y) & NEG_EDGE)                                            \
                                     *lpEdgeReg = *lpEdgeReg | (1<<(x));                         \
                                   else                                                          \
                                     *lpEdgeReg = *lpEdgeReg & ~(1<<(x));                        \
                                                                                                 \
                                   cnxt_kal_critsec_end (ksg);                                   \
                                 }
#endif /* #if ENABLE_LINUX_KERNEL_CODE */

#define GET_GPIO_INT_EDGE_NEG_BANK(b) *(LPREG)(GPI_NEG_EDGE_REG + ((b)*GPI_BANK_SIZE))
#define CLEAR_GPIO_INT_BANK(b, x) *(LPREG)(GPI_INT_REG + ((b)*GPI_BANK_SIZE)) = (1<<(x))
#define READ_GPIO_INT_BANK(b)         *(LPREG)(GPI_INT_REG + ((b)*GPI_BANK_SIZE))

/*******/
/* I2C */
/*******/
/******************************************************************************
 *       CNXT_IIC_MODE_REG                            (I2C_BASE + 0x00)
 *       CNXT_IIC_CTRL_REG                            (I2C_BASE + 0x04)
 *       CNXT_IIC_STAT_REG                            (I2C_BASE + 0x08)
 *       CNXT_IIC_RDATA_REG                           (I2C_BASE + 0x0C)
 *****************************************************************************/
#define I2C_BASE            (ASX0_BASE + 0xe0000)

#define I2C_BANK_SIZE 0x1000
#if ISTRINITYREVA
#define NUM_I2C_BANKS 2
#else
#define NUM_I2C_BANKS 3
#endif
#define I2C_BASE_UNIT(n) (I2C_BASE + I2C_BANK_SIZE*(n))

#define  CNXT_IIC_MODE_REG                               (I2C_BASE + 0x00)
#define     CNXT_IIC_MODE_SCL_OVRIDE_MASK                0x00000001
#define     CNXT_IIC_MODE_SCL_OVRIDE_SHIFT               0
#define     CNXT_IIC_MODE_SDA_OVRIDE_MASK                0x00000002
#define     CNXT_IIC_MODE_SDA_OVRIDE_SHIFT               1
#define     CNXT_IIC_MODE_HWCTRL_EN_MASK                 0x00000004
#define     CNXT_IIC_MODE_HWCTRL_EN_SHIFT                2
#define     CNXT_IIC_MODE_WAITST_EN_MASK                 0x00000008
#define     CNXT_IIC_MODE_WAITST_EN_SHIFT                3
#define     CNXT_IIC_MODE_MULTIMAST_EN_MASK              0x00000010
#define     CNXT_IIC_MODE_MULTIMAST_EN_SHIFT             4
#define     CNXT_IIC_MODE_BYTEORDER_LI_MASK              0x00000020
#define     CNXT_IIC_MODE_BYTEORDER_LI_SHIFT             5
#define     CNXT_IIC_MODE_CLKDIV_VALUE_MASK              0x0003FF00
#define     CNXT_IIC_MODE_CLKDIV_VALUE_SHIFT             8

#define  CNXT_IIC_CTRL_REG                               (I2C_BASE + 0x04)
#define     CNXT_IIC_CTRL_NUMBYTES_MASK                  0x00000003
#define     CNXT_IIC_CTRL_NUMBYTES_SHIFT                 0
#define     CNXT_IIC_CTRL_READACK_MASK                   0x00000004
#define     CNXT_IIC_CTRL_READACK_SHIFT                  2
#define     CNXT_IIC_CTRL_START_MASK                     0x00000010
#define     CNXT_IIC_CTRL_START_SHIFT                    4
#define     CNXT_IIC_CTRL_STOP_MASK                      0x00000020
#define     CNXT_IIC_CTRL_STOP_SHIFT                     5
#define     CNXT_IIC_CTRL_WRITEDATA_INST_MASK            0xFF
#define     CNXT_IIC_CTRL_WRITEDATA_INST_WIDTH           8
#define     CNXT_IIC_CTRL_WRITEDATA_NUM_INST             3
#define     CNXT_IIC_CTRL_MAX_NUM_WRITE                  3
#define     CNXT_IIC_CTRL_MAX_NUM_READ                   4

#define  CNXT_IIC_STAT_REG                               (I2C_BASE + 0x08)
#define     CNXT_IIC_STAT_INT_MASK                       0x00000001
#define     CNXT_IIC_STAT_INT_SHIFT                      0
#define     CNXT_IIC_STAT_WRITEACK_MASK                  0x00000002
#define     CNXT_IIC_STAT_WRITEACK_SHIFT                 1
#define     CNXT_IIC_STAT_SCL_MASK                       0x00000004
#define     CNXT_IIC_STAT_SCL_SHIFT                      2
#define     CNXT_IIC_STAT_SDA_MASK                       0x00000008
#define     CNXT_IIC_STAT_SDA_SHIFT                      3

#define  CNXT_IIC_READDATA_REG                           (I2C_BASE + 0x0C)
#define     CNXT_IIC_READDATA_INST_MASK                  0xFF
#define     CNXT_IIC_READDATA_INST_WIDTH                 8
#define     CNXT_IIC_READDATA_NUM_INST                   4

#define CNXT_IIC_MODE_REG_ADDR(iBank)  (I2C_BASE + (iBank)*I2C_BANK_SIZE + 0x00)
#define CNXT_IIC_CTRL_REG_ADDR(iBank)  (I2C_BASE + (iBank)*I2C_BANK_SIZE + 0x04)
#define CNXT_IIC_STAT_REG_ADDR(iBank)  (I2C_BASE + (iBank)*I2C_BANK_SIZE + 0x08)
#define CNXT_IIC_RDATA_REG_ADDR(iBank) (I2C_BASE + (iBank)*I2C_BANK_SIZE + 0x0C)

#if (CHIP_REV == REV_A_TRINITY)
/****************************************/
/* Memory Controller Registers  (Rev A) */
/****************************************/
/*****************************************************************************
 *
 *    DDR_CNTL_REG                                     (DDR_BASE + 0x00000000)
 *    
 ****************************************************************************/
#define DDR_BASE         (ASX1_BASE + 0)

#define DDR_CNTL_REG                                   (DDR_BASE + 0x00000000)
#define     DDR_CNTL_AREF_MASK                                 0x000001FF
#define     DDR_CNTL_AREF_SHIFT                                       0
#define     DDR_CNTL_SIZE_MASK                                 0x00000E00
#define     DDR_CNTL_SIZE_SHIFT                                       9
#define         DDR_CNTL_SIZE_064MBIT_PER_CHIP                    (0UL<<9)
#define         DDR_CNTL_SIZE_128MBIT_PER_CHIP                    (1UL<<9)
#define         DDR_CNTL_SIZE_256MBIT_PER_CHIP                    (2UL<<9)
#define         DDR_CNTL_SIZE_512MBIT_PER_CHIP                    (3UL<<9)
#define         DDR_CNTL_SIZE_1GIGBIT_PER_CHIP                    (4UL<<9)
#define     DDR_CNTL_SPEED_MASK                                0x00003000
#define     DDR_CNTL_SPEED_SHIFT                                     12
#define         DDR_CNTL_SPEED_DDR200_266                        (0UL<<12)
#define         DDR_CNTL_SPEED_DDR333                            (1UL<<12)
#define         DDR_CNTL_SPEED_DDR400A_B                         (2UL<<12)
#define         DDR_CNTL_SPEED_DDR400C                           (3UL<<12)
#define     DDR_CNTL_PAD_MASK                                  0x0000C000
#define     DDR_CNTL_PAD_SHIFT                                       14
#define     DDR_CNTL_RD_AUTO_MASK                              0x00070000
#define     DDR_CNTL_RD_AUTO_SHIFT                                   16
#define     DDR_CNTL_RD_CLK_MASK                               0x00080000
#define     DDR_CNTL_RD_CLK_SHIFT                                    19
#define     DDR_CNTL_RD_VALID_MASK                             0x00300000
#define     DDR_CNTL_RD_VALID_SHIFT                                  20
#define     DDR_CNTL_WIDTH_SEL_MASK                            0x00400000
#define     DDR_CNTL_WIDTH_SEL_SHIFT                                 22
#define     DDR_CNTL_CAS_MASK                                  0x03800000
#define     DDR_CNTL_CAS_SHIFT                                       23

#define DDR_NUM_TILE_RGNS 8
#define DDR_TILE_RGN_BASE (DDR_BASE + 0x100)
#define DDR_TILE_RGN_SIZE 0x10
#define DDR_TILE_RGN_MIN_SIZE (32*1024)
#define DDR_TILE_RGN_SIZE_GRANULARITY (32*1024)
#define DDR_TILE_RGN_MAX_SIZE (32*1024*1024)

#define DDR_TILE_RGN_START_REG(x)                    (DDR_TILE_RGN_BASE + 0x00 \
                                                      + (x)*DDR_TILE_RGN_SIZE)
#define DDR_TILE_RGN_ADDR_MASK                                 0x0FFF8000
#define DDR_TILE_RGN_END_REG(x)                      (DDR_TILE_RGN_BASE + 0x04 \
                                                      + (x)*DDR_TILE_RGN_SIZE)
#define DDR_TILE_RGN_CNTL_REG(x)                     (DDR_TILE_RGN_BASE + 0x08 \
                                                      + (x)*DDR_TILE_RGN_SIZE)
#define     DDR_TILE_RGN_CNTL_ENABLE_MASK                      0x00000001
#define     DDR_TILE_RGN_CNTL_ENABLE_SHIFT                            0
#define         DDR_TILE_RGN_ENABLE                               (1UL<<0)
#define         DDR_TILE_RGN_DISABLE                              (0UL<<0)
#define     DDR_TILE_RGN_CNTL_TILE_WIDTH_MASK                  0x000000006
#define     DDR_TILE_RGN_CNTL_TILE_WIDTH_SHIFT                        1
#define         DDR_TILE_RGN_TILE_WIDTH_32                        (0UL<<1)
#define         DDR_TILE_RGN_TILE_WIDTH_64                        (1UL<<1)
#define         DDR_TILE_RGN_TILE_WIDTH_128                       (2UL<<1)
#define         DDR_TILE_RGN_TILE_WIDTH_256                       (3UL<<1)
#define     DDR_TILE_RGN_CNTL_TILE_HEIGHT_MASK                 0x000000018
#define     DDR_TILE_RGN_CNTL_TILE_HEIGHT_SHIFT                       3
#define         DDR_TILE_RGN_TILE_HEIGHT_8                        (0UL<<3)
#define         DDR_TILE_RGN_TILE_HEIGHT_16                       (1UL<<3)
#define         DDR_TILE_RGN_TILE_HEIGHT_32                       (2UL<<3)
#define         DDR_TILE_RGN_TILE_HEIGHT_64                       (3UL<<3)
#define     DDR_TILE_RGN_CNTL_V_ORDER_MASK                     0x00000020
#define     DDR_TILE_RGN_CNTL_V_ORDER_SHIFT                           5
#define         DDR_TILE_RGN_V_ORDER_NORMAL                       (0UL<<5)
#define         DDR_TILE_RGN_V_ORDER_INVERT                       (1UL<<5)
#define     DDR_TILE_RGN_CNTL_H_ORDER_MASK                     0x00000040
#define     DDR_TILE_RGN_CNTL_H_ORDER_SHIFT                           6
#define         DDR_TILE_RGN_H_ORDER_NORMAL                       (0UL<<6)
#define         DDR_TILE_RGN_H_ORDER_INVERT                       (1UL<<6)

#define DDR_TILE_RGN_WIDTH_REG(x)                    (DDR_TILE_RGN_BASE + 0x0C \
                                                      + (x)*DDR_TILE_RGN_SIZE)
#define     DDR_TILE_RGN_WIDTH_MASK                            0x0000003F
#define     DDR_TILE_RGN_WIDTH_SHIFT                                  0

#define DDR_RPR_CNTL_REG(x)                            (DDR_BASE+0x200+(x<<2))
#define     DDR_RPR_CNTL_BUF_SIZE_MASK                         0x00000003
#define     DDR_RPR_CNTL_BUF_SIZE_SHIFT                               0
#define     DDR_RPR_CNTL_RD_PF_EN_MASK                         0x00000004
#define     DDR_RPR_CNTL_RD_PF_EN_SHIFT                               2
#define     DDR_RPR_CNTL_WR_MODE_MASK                          0x00000018
#define     DDR_RPR_CNTL_WR_MODE_SHIFT                                3
#define     DDR_RPR_CNTL_RD_THRES_MASK                         0x00000060
#define     DDR_RPR_CNTL_RD_THRES_SHIFT                               5
#define     DDR_RPR_CNTL_PRI_BASE_MASK                         0x00000780
#define     DDR_RPR_CNTL_PRI_BASE_SHIFT                               7
#define     DDR_RPR_CNTL_PRI_INC_MASK                          0x00007800
#define     DDR_RPR_CNTL_PRI_INC_SHIFT                               11
#define     DDR_RPR_CNTL_ENTRY_VALID_MASK                      0x00008000
#define     DDR_RPR_CNTL_ENTRY_VALID_SHIFT                           15
#define     DDR_RPR_CNTL_MASTER_AID_MASK                       0x00FC0000
#define     DDR_RPR_CNTL_MASTER_AID_SHIFT                            18
#define     DDR_RPR_CNTL_BASE_BUF_IDX_MASK                     0x3F000003
#define     DDR_RPR_CNTL_BASE_BUF_IDX_SHIFT                          24

#define DDR_MC_PRIORITY_CAP_REG                        (DDR_BASE + 0x300)
#define     DDR_MC_PRIORITY_CAP_MASK                           0x0000000F
#define     DDR_MC_PRIORITY_CAP_SHIFT                                 0
#define     DDR_MC_PRIORITY_CAP_LOCK_MASK                      0x00000010
#define     DDR_MC_PRIORITY_CAP_LOCK_SHIFT                            4
#define         DDR_MC_PRIORITY_CAP_LOCK_ENABLE                    (1<<4)
#define         DDR_MC_PRIORITY_CAP_LOCK_DISABLE                   (0<<4)

#define DDR_DELAY_REG                                  (DDR_BASE + 0x500)
#define     DDR_DELAY_DLL_REFRESH_MASK                         0x00000001
#define     DDR_DELAY_DLL_REFRESH_SHIFT                               0
#define     DDR_DELAY_DLL_FAST_LOCK_MASK                       0x00000002
#define     DDR_DELAY_DLL_FAST_LOCK_SHIFT                             1
#define     DDR_DELAY_DLL_OVERRIDE_MASK                        0x00000004
#define     DDR_DELAY_DLL_OVERRIDE_SHIFT                              2
#define         DDR_DELAY_DLL_OVERRIDE_ENABLED                     (0<<2)
#define         DDR_DELAY_DLL_OVERRIDE_DISABLED                    (1<<2)
#define     DDR_DELAY_RD_DELAY_MASK                            0x00000FF0
#define     DDR_DELAY_RD_DELAY_SHIFT                                  4
#define     DDR_DELAY_WR_DELAY_MASK                            0x000FF000
#define     DDR_DELAY_WR_DELAY_SHIFT                                 12
#define     DDR_DELAY_RD_SKEW_MASK                             0x00300000
#define     DDR_DELAY_RD_SKEW_SHIFT                                  20
#define     DDR_DELAY_WR_SKEW_MASK                             0x00C00000
#define     DDR_DELAY_WR_SKEW_SHIFT                                  22


#define HSX_BUS_0          0
#define HSX_BUS_1          1
#define HSX_BUS_2          2


#define DDR_RPR_IPIT       0
#define DDR_RPR_DPIT       1
#define DDR_RPR_PCI        2
#define DDR_RPR_ATA        3
#define DDR_RPR_DMA        4
#define DDR_RPR_ENCRYPT    5
#define DDR_RPR_JTAG       6
#define DDR_RPR_GXA        7
#define DDR_RPR_USB        8
#define DDR_RPR_SBM        9
#define DDR_RPR_HSP       10
#define DDR_RPR_TSP0      11
#define DDR_RPR_TSP1      12
#define DDR_RPR_TSP2      13
#define DDR_RPR_TSP3      14
#define DDR_RPR_BSP       15
#define DDR_RPR_MBF       16
#define DDR_RPR_MBP       17
#define DDR_RPR_AMP       18
#define DDR_RPR_APP       19
#define DDR_RPR_IMP       20
#define DDR_RPR_DMA1      21
#define DDR_RPR_DMA2      22
#define DDR_RPR_DNT0      23
#define DDR_RPR_DNT1      24
#define DDR_RPR_DNT2      25
#define DDR_RPR_DNT3      26
#define DDR_RPR_DRM0      27
#define DDR_RPR_DRM1      28
#define DDR_RPR_ELVIS0    29
#define DDR_RPR_ELVIS1    30

#define DDR_16MB_64     0x00000000
#define DDR_32MB_128    0x00000001
#define DDR_64MB_256    0x00000002
#define DDR_128MB_512   0x00000003
#define DDR_256MB_1024  0x00000004

#else /* #if (CHIP_REV == REV_A_TRINITY) */
/***************************************************/
/* Memory Controller Registers  (Rev B and Higher) */
/***************************************************/
#define DDR_BASE (ASX1_BASE + 0x0000)

#define MC_PRIORITY_ARM_INST_REG             (DDR_BASE + 0x000)
#define MC_PRIORITY_ARM_DATA_REG             (DDR_BASE + 0x004)
#define MC_PRIORITY_PCI_REG                  (DDR_BASE + 0x008)
#define MC_PRIORITY_ATA_REG                  (DDR_BASE + 0x00C)
#define MC_PRIORITY_DMA_REG                  (DDR_BASE + 0x010)
#define MC_PRIORITY_CRYPT_REG                (DDR_BASE + 0x014)
#define MC_PRIORITY_JTAG_REG                 (DDR_BASE + 0x018)
#define MC_PRIORITY_GXA_REG                  (DDR_BASE + 0x01C)
#define MC_PRIORITY_USB0_REG                 (DDR_BASE + 0x020)
#define MC_PRIORITY_USB1_REG                 (DDR_BASE + 0x024)
#define MC_PRIORITY_SBM_REG                  (DDR_BASE + 0x028)
#define MC_PRIORITY_SSP_REG                  (DDR_BASE + 0x02C)
#define MC_PRIORITY_SATA_REG                 (DDR_BASE + 0x030)
#define MC_PRIORITY_TSP0_REG                 (DDR_BASE + 0x044)
#define MC_PRIORITY_TSP1_REG                 (DDR_BASE + 0x048)
#define MC_PRIORITY_TSP2_REG                 (DDR_BASE + 0x04C)
#define MC_PRIORITY_TSP3_REG                 (DDR_BASE + 0x050)
#define MC_PRIORITY_BSP_REG                  (DDR_BASE + 0x054)
#define MC_PRIORITY_MBF_REG                  (DDR_BASE + 0x058)
#define MC_PRIORITY_MBP_REG                  (DDR_BASE + 0x05C)
#define MC_PRIORITY_AMP_REG                  (DDR_BASE + 0x060)
#define MC_PRIORITY_APP_REG                  (DDR_BASE + 0x064)
#define MC_PRIORITY_IMP0_REG                 (DDR_BASE + 0x068)
#define MC_PRIORITY_IMP1_REG                 (DDR_BASE + 0x06C)
#define MC_PRIORITY_IMP2_REG                 (DDR_BASE + 0x070)
#define MC_PRIORITY_IMP3_REG                 (DDR_BASE + 0x074)
#define MC_PRIORITY_NU0_REG                  (DDR_BASE + 0x078)
#define MC_PRIORITY_DNT_REG                  (DDR_BASE + 0x080)
#define MC_PRIORITY_DRM00_REG                (DDR_BASE + 0x090)
#define MC_PRIORITY_DRM01_REG                (DDR_BASE + 0x094)
#define MC_PRIORITY_DRM02_REG                (DDR_BASE + 0x098)
#define MC_PRIORITY_DRM03_REG                (DDR_BASE + 0x09C)
#define MC_PRIORITY_DRM10_REG                (DDR_BASE + 0x0A0)
#define MC_PRIORITY_DRM11_REG                (DDR_BASE + 0x0A4)
#define MC_PRIORITY_DRM12_REG                (DDR_BASE + 0x0A8)
#define MC_PRIORITY_DRM13_REG                (DDR_BASE + 0x0AC)
#define MC_PRIORITY_PPU_REG                  (DDR_BASE + 0x0B0)
#define     MC_PRIORITY_QUEUE_RESERVE_MASK            0x03000000
#define     MC_PRIORITY_QUEUE_RESERVE_SHIFT                24
#define     MC_PRIORITY_STRICT_ORDER_MASK             0x00010000
#define     MC_PRIORITY_STRICT_ORDER_SHIFT                 16
#define     MC_PRIORITY_PRIORITY_CNT_MASK             0x00001F00
#define     MC_PRIORITY_PRIORITY_CNT_SHIFT                  8
#define     MC_PRIORITY_PRIORITY_LEVEL_MASK           0x00000007
#define     MC_PRIORITY_PRIORITY_LEVEL_SHIFT                0

/* Todo: Are these values correct for Rev B ??? */
#define MC_NUM_TILE_RGNS                  (8)
#define MC_TILE_RGN_MIN_SIZE              (32*1024)
#define MC_TILE_RGN_SIZE_GRANULARITY      (32*1024)
#define MC_TILE_RGN_MAX_SIZE              (64*1024*1024)

/* Map MC to DDR defines (for ease of A to B common software) */
#define DDR_NUM_TILE_RGNS                 (MC_NUM_TILE_RGNS)
#define DDR_TILE_RGN_MIN_SIZE             (MC_TILE_RGN_MIN_SIZE)
#define DDR_TILE_RGN_SIZE_GRANULARITY     (MC_TILE_RGN_SIZE_GRANULARITY)
#define DDR_TILE_RGN_MAX_SIZE             (MC_TILE_RGN_MAX_SIZE)

#define MC_TILE0_START_REG                   (DDR_BASE + 0x200)
#define MC_TILE0_END_REG                     (DDR_BASE + 0x204)
#define MC_TILE0_CTL_REG                     (DDR_BASE + 0x208)
#define MC_TILE1_START_REG                   (DDR_BASE + 0x20C)
#define MC_TILE1_END_REG                     (DDR_BASE + 0x210)
#define MC_TILE1_CTL_REG                     (DDR_BASE + 0x214)
#define MC_TILE2_START_REG                   (DDR_BASE + 0x218)
#define MC_TILE2_END_REG                     (DDR_BASE + 0x21C)
#define MC_TILE2_CTL_REG                     (DDR_BASE + 0x220)
#define MC_TILE3_START_REG                   (DDR_BASE + 0x224)
#define MC_TILE3_END_REG                     (DDR_BASE + 0x228)
#define MC_TILE3_CTL_REG                     (DDR_BASE + 0x22C)
#define MC_TILE4_START_REG                   (DDR_BASE + 0x230)
#define MC_TILE4_END_REG                     (DDR_BASE + 0x234)
#define MC_TILE4_CTL_REG                     (DDR_BASE + 0x238)
#define MC_TILE5_START_REG                   (DDR_BASE + 0x23C)
#define MC_TILE5_END_REG                     (DDR_BASE + 0x240)
#define MC_TILE5_CTL_REG                     (DDR_BASE + 0x244)
#define MC_TILE6_START_REG                   (DDR_BASE + 0x248)
#define MC_TILE6_END_REG                     (DDR_BASE + 0x24C)
#define MC_TILE6_CTL_REG                     (DDR_BASE + 0x250)
#define MC_TILE7_START_REG                   (DDR_BASE + 0x254)
#define MC_TILE7_END_REG                     (DDR_BASE + 0x258)
#define MC_TILE7_CTL_REG                     (DDR_BASE + 0x25C)

#define MC_TILE_START_REG(x)              ((MC_TILE0_START_REG) + (x)*0x0C)
#define     MC_TILE_START_SADDR_MASK                  0x1FFFC000
#define     MC_TILE_START_SADDR_SHIFT                      14

#define MC_TILE_END_REG(x)                ((MC_TILE0_END_REG) + (x)*0x0C)
#define     MC_TILE_END_EADDR_MASK                    0x1FFFC000
#define     MC_TILE_END_EADDR_SHIFT                        14

#define MC_TILE_CTL_REG(x)                ((MC_TILE0_CTL_REG) + (x)*0x0C)
#define     MC_TILE_CTL_REGION_W_MASK                 0x00000F00
#define     MC_TILE_CTL_REGION_W_SHIFT                      8
#define     MC_TILE_CTL_TILE_ORDER_H_MASK             0x00000040
#define     MC_TILE_CTL_TILE_ORDER_H_SHIFT                  6
#define     MC_TILE_CTL_TILE_ORDER_V_MASK             0x00000020
#define     MC_TILE_CTL_TILE_ORDER_V_SHIFT                  5
#define     MC_TILE_CTL_TILE_EN_MASK                  0x00000001
#define     MC_TILE_CTL_TILE_EN_SHIFT                       0

#define MC_CFG0_REG                          (DDR_BASE + 0x300)
#define     MC_CFG0_WTR_INT_MASK                      0x20000000
#define     MC_CFG0_WTR_INT_SHIFT                          29
#define     MC_CFG0_APRECHG_BIT_MASK                  0x0F000000
#define     MC_CFG0_APRECHG_BIT_SHIFT                      24
#define     MC_CFG0_CS_SEL_MASK                       0x00800000
#define     MC_CFG0_CS_SEL_SHIFT                           23
#define     MC_CFG0_DRIVE_MASK                        0x00100000
#define     MC_CFG0_DRIVE_SHIFT                            20
#define     MC_CFG0_BURST_LEN_MASK                    0x00040000
#define     MC_CFG0_BURST_LEN_SHIFT                        18
#define     MC_CFG0_WIDTH_SEL_MASK                    0x00010000
#define     MC_CFG0_WIDTH_SEL_SHIFT                        16
#define     MC_CFG0_ROW_BITS_MASK                     0x00000300
#define     MC_CFG0_ROW_BITS_SHIFT                          8
#define     MC_CFG0_COL_BITS_MASK                     0x00000003
#define     MC_CFG0_COL_BITS_SHIFT                          0

#define MC_CFG1_REG                          (DDR_BASE + 0x304)
#define     MC_CFG1_ENCRYPT_EN_MASK                   0x20000000
#define     MC_CFG1_ENCRYPT_EN_SHIFT                       29
#define     MC_CFG1_INIT_SELECT_MASK                  0x00030000
#define     MC_CFG1_INIT_SELECT_SHIFT                      16
#define     MC_CFG1_RD_LATENCY_MASK                   0x00000007
#define     MC_CFG1_RD_LATENCY_SHIFT                        0

#define MC_CFG2_REG                          (DDR_BASE + 0x308)
#define     MC_CFG2_DLL_REFRESH_DELAY_MASK            0x60000000
#define     MC_CFG2_DLL_REFRESH_DELAY_SHIFT                29
#define     MC_CFG2_DLL_LOCK_IGNORE_MASK              0x08000000
#define     MC_CFG2_DLL_LOCK_IGNORE_SHIFT                  27
#define     MC_CFG2_WB_EARLY_HIT_MASK                 0x04000000
#define     MC_CFG2_WB_EARLY_HIT_SHIFT                     26
#define     MC_CFG2_AUTO_PDN_MASK                     0x02000000
#define     MC_CFG2_AUTO_PDN_SHIFT                         25
#define     MC_CFG2_PREFETCH_EN_MASK                  0x01000000
#define     MC_CFG2_PREFETCH_EN_SHIFT                      24
#define     MC_CFG2_REFPOST_MASK                      0x000F0000
#define     MC_CFG2_REFPOST_SHIFT                          16
#define     MC_CFG2_WR_MODE_LEN_MASK                  0x00000700
#define     MC_CFG2_WR_MODE_LEN_SHIFT                       8
#define     MC_CFG2_WINDOW_SIZE_MASK                  0x00000007
#define     MC_CFG2_WINDOW_SIZE_SHIFT                       0

#define MC_PARAM0_REG                        (DDR_BASE + 0x30C)
#define     MC_PARAM0_TRC_MASK                        0x1F000000
#define     MC_PARAM0_TRC_SHIFT                            24
#define     MC_PARAM0_TRAS_MASK                       0x000F0000
#define     MC_PARAM0_TRAS_SHIFT                           16
#define     MC_PARAM0_TRCDWR_MASK                     0x00000700
#define     MC_PARAM0_TRCDWR_SHIFT                          8
#define     MC_PARAM0_TRCDRD_MASK                     0x00000007
#define     MC_PARAM0_TRCDRD_SHIFT                          0

#define MC_PARAM1_REG                        (DDR_BASE + 0x310)
#define     MC_PARAM1_TRRD_MASK                       0x03000000
#define     MC_PARAM1_TRRD_SHIFT                           24
#define     MC_PARAM1_TWR_MASK                        0x000F0000
#define     MC_PARAM1_TWR_SHIFT                            16
#define     MC_PARAM1_TWTR_MASK                       0x00000F00
#define     MC_PARAM1_TWTR_SHIFT                            8
#define     MC_PARAM1_TRP_MASK                        0x00000007
#define     MC_PARAM1_TRP_SHIFT                             0

#define MC_PARAM2_REG                        (DDR_BASE + 0x314)
#define     MC_PARAM2_TRTW_MASK                       0x07000000
#define     MC_PARAM2_TRTW_SHIFT                           24
#define     MC_PARAM2_TRFC_MASK                       0x007F0000
#define     MC_PARAM2_TRFC_SHIFT                           16
#define     MC_PARAM2_TREFI_MASK                      0x00000FFF
#define     MC_PARAM2_TREFI_SHIFT                           0

#define MC_PARAM3_REG                        (DDR_BASE + 0x318)
#define     MC_PARAM3_TRTP_MASK                       0x0F000000
#define     MC_PARAM3_TRTP_SHIFT                           24
#define     MC_PARAM3_TCKE_MASK                       0x00070000
#define     MC_PARAM3_TCKE_SHIFT                           16
#define     MC_PARAM3_TXP_MASK                        0x00000700
#define     MC_PARAM3_TXP_SHIFT                             8
#define     MC_PARAM3_TMRD_MASK                       0x0000001F
#define     MC_PARAM3_TMRD_SHIFT                            0

#define MC_PARAM4_REG                        (DDR_BASE + 0x31C)
#define     MC_PARAM4_TXSNR_MASK                      0x00FF0000
#define     MC_PARAM4_TXSNR_SHIFT                          16
#define     MC_PARAM4_TXSRD_MASK                      0x0000FFFF
#define     MC_PARAM4_TXSRD_SHIFT                           0

#define MC_MRS_REG                           (DDR_BASE + 0x320)
#define     MC_MRS_RFU_MASK                           0x0000E000
#define     MC_MRS_FRU_SHIFT                               13
#define     MC_MRS_PD_MASK                            0x00001000
#define     MC_MRS_PD_SHIFT                                12
#define     MC_MRS_WR_MASK                            0x00000E00
#define     MC_MRS_WR_SHIFT                                 9
#define     MC_MRS_DLL_RESET_MASK                     0x00000100
#define     MC_MRS_DLL_RESET_SHIFT                          8
#define     MC_MRS_TM_MASK                            0x00000080
#define     MC_MRS_TM_SHIFT                                 7
#define     MC_MRS_CAS_LAT_MASK                       0x00000070
#define     MC_MRS_CAS_LAT_SHIFT                            4
#define     MC_MRS_BT_MASK                            0x00000008
#define     MC_MRS_BT_SHIFT                                 3
#define     MC_MRS_BL_MASK                            0x00000007
#define     MC_MRS_BL_SHIFT                                 0

#define MC_EMRS1_REG                         (DDR_BASE + 0x324)
#define     MC_EMRS1_RFU_MASK                         0x0000E000
#define     MC_EMRS1_RFU_SHIFT                             13
#define     MC_EMRS1_QOFF_MASK                        0x00001000
#define     MC_EMRS1_QOFF_SHIFT                            12
#define     MC_EMRS1_RDQS_MASK                        0x00000800
#define     MC_EMRS1_RDQS_SHIFT                            11
#define     MC_EMRS1_DQSBAR_MASK                      0x00000400
#define     MC_EMRS1_DQSBAR_SHIFT                          10
#define     MC_EMRS1_QCD_MASK                         0x00000380
#define     MC_EMRS1_QCD_SHIFT                              7
#define     MC_EMRS1_RTT1_MASK                        0x00000040
#define     MC_EMRS1_RTT1_SHIFT                             6
#define     MC_EMRS1_AL_MASK                          0x00000038
#define     MC_EMRS1_AL_SHIFT                               3
#define     MC_EMRS1_RTT0_MASK                        0x00000004
#define     MC_EMRS1_RTT0_SHIFT                             2
#define     MC_EMRS1_DIC_MASK                         0x00000002
#define     MC_EMRS1_DIC_SHIFT                              1
#define     MC_EMRS1_DLL_MASK                         0x00000001
#define     MC_EMRS1_DLL_SHIFT                              0

#define MC_EMRS2_REG                         (DDR_BASE + 0x328)
#define     MC_EMRS2_DFU_MASK                         0x0000FFFF
#define     MC_EMRS2_DFU_SHIFT                              0

#define MC_EMRS3_REG                         (DDR_BASE + 0x32C)
#define     MC_EMRS3_DFU_MASK                         0x0000FFFF
#define     MC_EMRS3_DFU_SHIFT                              0

#define MC_DLL_CTL_CLOCK_REG                 (DDR_BASE + 0x330)
#define     MC_DLL_CTL_CLOCK_REF_EARLY_LOCK_MASK      0x80000000
#define     MC_DLL_CTL_CLOCK_REF_EARLY_LOCK_SHIFT          31
#define     MC_DLL_CTL_CLOCK_CLK2X_LONG_DELAY_MASK    0x40000000
#define     MC_DLL_CTL_CLOCK_CLK2X_LONG_DELAY_SHIFT        30
#define     MC_DLL_CTL_CLOCK_OVERLAP_AVE_MASK         0x20000000
#define     MC_DLL_CTL_CLOCK_OVERLAP_AVE_SHIFT             29
#define     MC_DLL_CTL_CLOCK_CLK2X_SYNC_LONG_MASK     0x10000000
#define     MC_DLL_CTL_CLOCK_CLK2X_SYNC_LONG_SHIFT         28
#define     MC_DLL_CTL_CLOCK_DQS_GATE_MASK            0x0F000000
#define     MC_DLL_CTL_CLOCK_DQS_GATE_SHIFT                24
#define     MC_DLL_CTL_CLOCK_CLK2X_SYNC_OVER_MASK     0x00FF0000
#define     MC_DLL_CTL_CLOCK_CLK2X_SYNC_OVER_SHIFT         16
#define     MC_DLL_CTL_CLOCK_CLK2X_QTR_OVER_MASK      0x0000FF00
#define     MC_DLL_CTL_CLOCK_CLK2X_QTR_OVER_SHIFT           8
#define     MC_DLL_CTL_CLOCK_AUTO_PHASE_MASK          0x00000080
#define     MC_DLL_CTL_CLOCK_AUTO_PHASE_SHIFT               7
#define     MC_DLL_CTL_CLOCK_PHASE_SEL_MASK           0x00000040
#define     MC_DLL_CTL_CLOCK_PHASE_SEL_SHIFT                6
#define     MC_DLL_CTL_CLOCK_CLKOUT_DELAY_MASK        0x00000030
#define     MC_DLL_CTL_CLOCK_CLKOUT_DELAY_SHIFT             4
#define     MC_DLL_CTL_CLOCK_CLK_INV_MASK             0x00000008
#define     MC_DLL_CTL_CLOCK_CLK_INV_SHIFT                  3
#define     MC_DLL_CTL_CLOCK_FORCE_RESYNC_MASK        0x00000004
#define     MC_DLL_CTL_CLOCK_FORCE_RESYNC_SHIFT             2
#define     MC_DLL_CTL_CLOCK_FASTLOCK_MASK            0x00000002
#define     MC_DLL_CTL_CLOCK_FASTLOCK_SHIFT                 1
#define     MC_DLL_CTL_CLOCK_REF_RELOCK_MASK          0x00000001
#define     MC_DLL_CTL_CLOCK_REF_RELOCK_SHIFT               0

#define MC_DLL_CTL_SKEW_REG                  (DDR_BASE + 0x334)
#define     MC_DLL_CTL_SKEW_CLK2X_QTR_SKEW_MASK       0xFF000000
#define     MC_DLL_CTL_SKEW_CLK2X_QTR_SKEW_SHIFT           24
#define     MC_DLL_CTL_SKEW_CAP_CLK_SKEW_MASK         0x00FF0000
#define     MC_DLL_CTL_SKEW_CAP_CLK_SKEW_SHIFT             16
#define     MC_DLL_CTL_SKEW_READ_SKEW_MASK            0x0000FF00
#define     MC_DLL_CTL_SKEW_READ_SKEW_SHFIT                     8
#define     MC_DLL_CTL_SKEW_WRITE_SKEW_MASK           0x000000FF
#define     MC_DLL_CTL_SKEW_WRITE_SKEW_SHIFT                0

#define MC_DLL_CTL_OVERRIDE0_REG             (DDR_BASE + 0x338)
#define     MC_DLL_CTL_OVERRIDE0_CAP_CLK_OVER_MASK    0x00FF0000
#define     MC_DLL_CTL_OVERRIDE0_CAP_CLK_OVER_SHIFT        16
#define     MC_DLL_CTL_OVERRIDE0_READ_OVER_MASK       0x0000FF00
#define     MC_DLL_CTL_OVERRIDE0_READ_OVER_SHIFT            8
#define     MC_DLL_CTL_OVERRIDE0_WRITE_OVER_MASK      0x000000FF
#define     MC_DLL_CTL_OVERRIDE0_WRITE_OVER_SHIFT           0

#define MC_DLL_CTL_OVERRIDE1_REG             (DDR_BASE + 0x33C)
#define     MC_DLL_CTL_OVERRIDE1_DQ_OE_END_MASK       0x000000F0
#define     MC_DLL_CTL_OVERRIDE1_DQ_OE_END_SHIFT            4
#define     MC_DLL_CTL_OVERRIDE1_DQ_OE_START_MASK     0x0000000F
#define     MC_DLL_CTL_OVERRIDE1_DQ_OE_START_SHIFT          0


#define MC_INTR_EN_REG                       (DDR_BASE + 0x340)
#define MC_INTR_STAT_REG                     (DDR_BASE + 0x344)
#define     MC_INTR_DBG_HIT3_MASK                     0x00000080
#define     MC_INTR_DBG_HIT3_SHIFT                          7
#define     MC_INTR_DBG_HIT2_MASK                     0x00000040
#define     MC_INTR_DBG_HIT2_SHIFT                          6
#define     MC_INTR_DBG_HIT1_MASK                     0x00000020
#define     MC_INTR_DBG_HIT1_SHIFT                          5
#define     MC_INTR_DBG_HIT0_MASK                     0x00000010
#define     MC_INTR_DBG_HIT0_SHIFT                          4
#define     MC_INTR_EVENT2_MASK                       0x00000008
#define     MC_INTR_EVENT2_SHIFT                            3
#define     MC_INTR_EVENT1_MASK                       0x00000004
#define     MC_INTR_EVENT1_SHIFT                            2
#define     MC_INTR_EVENT0_MASK                       0x00000002
#define     MC_INTR_EVENT0_SHIFT                            1
#define     MC_INTR_EVENT_TIM_MASK                    0x00000001
#define     MC_INTR_EVENT_TIM_SHIFT                         0

#define MC_CTL_REG                           (DDR_BASE + 0x380)
#define     MC_CTL_PDN_STATE_MASK                     0x00030000
#define     MC_CTL_PDN_STATE_SHIFT                         16
#define     MC_CTL_SUSPEND_MASK                       0x00000002
#define     MC_CTL_SUSPEND_SHIFT                            1
#define     MC_CTL_START_MASK                         0x00000001
#define     MC_CTL_START_SHIFT                              0

#define MC_MANUAL_REG                        (DDR_BASE + 0x388)
#define     MC_MANUAL_CS_MASK                         0x10000000
#define     MC_MANUAL_CS_SHIFT                             28
#define     MC_MANUAL_RAS_MASK                        0x08000000
#define     MC_MANUAL_RAS_SHIFT                            27
#define     MC_MANUAL_CAS_MASK                        0x04000000
#define     MC_MANUAL_CAS_SHIFT                            26
#define     MC_MANUAL_WE_MASK                         0x02000000
#define     MC_MANUAL_WE_SHIFT                             25
#define     MC_MANUAL_CKE_MASK                        0x01000000
#define     MC_MANUAL_CKE_SHIFT                            24
#define     MC_MANUAL_BA_MASK                         0x00030000
#define     MC_MANUAL_BA_SHIFT                             16
#define     MC_MANUAL_ADDR_MASK                       0x00003FFF
#define     MC_MANUAL_ADDR_SHIFT                            0

#define MC_DLL_OBSERVE0_REG                  (DDR_BASE + 0x390)
#define     MC_DLL_OBSERVE0_CLK2X_SLAVE_DELAY_MASK    0xFF000000
#define     MC_DLL_OBSERVE0_CLK2X_SLAVE_DELAY_SHIFT        24
#define     MC_DLL_OBSERVE0_CLK2X_MASTER_DELAY_MASK   0x00FF0000
#define     MC_DLL_OBSERVE0_CLK2X_MASTER_DELAY_SHIFT       16
#define     MC_DLL_OBSERVE0_QTR_SLAVE_DELAY_MASK      0x0000FF00
#define     MC_DLL_OBSERVE0_QTR_SLAVE_DELAY_SHIFT           8
#define     MC_DLL_OBSERVE0_QTR_MASTER_DELAY_MASK     0x000000FF
#define     MC_DLL_OBSERVE0_QTR_MASTER_DELAY_SHIFT          0

#define MC_DLL_OBSERVE1_REG                  (DDR_BASE + 0x394)
#define     MC_DLL_OBSERVE1_AUTO_PHASE_OBS_MASK       0x80000000
#define     MC_DLL_OBSERVE1_AUTO_PHASE_OBS_SHIFT           31
#define     MC_DLL_OBSERVE1_CLK2X_CTL_OBS_MASK        0x03FF0000
#define      MC_DLL_OBSERVE1_CLK2X_CTL_OBS_SHIFT           16
#define     MC_DLL_OBSERVE1_QTR_CTL_OBS_MASK          0x000003FF
#define     MC_DLL_OBSERVE1_QTR_CTL_OBS_SHIFT               0

#define MC_RANDOM_REG                        (DDR_BASE + 0x398)

#define MC_LAT_MON0_CTL_REG                  (DDR_BASE + 0x400)
#define MC_LAT_MON1_CTL_REG                  (DDR_BASE + 0x404)
#define MC_LAT_MON2_CTL_REG                  (DDR_BASE + 0x408)
#define MC_LAT_MON3_CTL_REG                  (DDR_BASE + 0x40C)
#define MC_LAT_MON4_CTL_REG                  (DDR_BASE + 0x410)
#define MC_LAT_MON5_CTL_REG                  (DDR_BASE + 0x414)

#define MC_LAT_MON_CTL_REG(x)             ((MC_LAT_MON0_CTL_REG) + (x)*0x04)
#define     MC_LAT_MON_CTL_LAT_WR_SEL_MASK            0x00040000
#define     MC_LAT_MON_CTL_LAT_WR_SEL_SHIFT                18
#define     MC_LAT_MON_CTL_LAT_MON_EN_MASK            0x00030000
#define     MC_LAT_MON_CTL_LAT_MON_EN_SHIFT                16
#define     MC_LAT_MON_CTL_MASTER_ID_MASK             0x0000003F
#define     MC_LAT_MON_CTL_MASTER_ID_SHIFT                  0

#define MC_LAT_MON0_TOTAL_REG                (DDR_BASE + 0x420)
#define MC_LAT_MON0_MAX_REG                  (DDR_BASE + 0x424)
#define MC_LAT_MON0_ACCESS_REG               (DDR_BASE + 0x428)
#define MC_LAT_MON0_WORDS_REG                (DDR_BASE + 0x42C)
#define MC_LAT_MON1_TOTAL_REG                (DDR_BASE + 0x430)
#define MC_LAT_MON1_MAX_REG                  (DDR_BASE + 0x434)
#define MC_LAT_MON1_ACCESS_REG               (DDR_BASE + 0x438)
#define MC_LAT_MON1_WORDS_REG                (DDR_BASE + 0x43C)
#define MC_LAT_MON2_TOTAL_REG                (DDR_BASE + 0x440)
#define MC_LAT_MON2_MAX_REG                  (DDR_BASE + 0x444)
#define MC_LAT_MON2_ACCESS_REG               (DDR_BASE + 0x448)
#define MC_LAT_MON2_WORDS_REG                (DDR_BASE + 0x44C)
#define MC_LAT_MON3_TOTAL_REG                (DDR_BASE + 0x450)
#define MC_LAT_MON3_MAX_REG                  (DDR_BASE + 0x454)
#define MC_LAT_MON3_ACCESS_REG               (DDR_BASE + 0x458)
#define MC_LAT_MON3_WORDS_REG                (DDR_BASE + 0x45C)
#define MC_LAT_MON4_TOTAL_REG                (DDR_BASE + 0x460)
#define MC_LAT_MON4_MAX_REG                  (DDR_BASE + 0x464)
#define MC_LAT_MON4_ACCESS_REG               (DDR_BASE + 0x468)
#define MC_LAT_MON4_WORDS_REG                (DDR_BASE + 0x46C)
#define MC_LAT_MON5_TOTAL_REG                (DDR_BASE + 0x470)
#define MC_LAT_MON5_MAX_REG                  (DDR_BASE + 0x474)
#define MC_LAT_MON5_ACCESS_REG               (DDR_BASE + 0x478)
#define MC_LAT_MON5_WORDS_REG                (DDR_BASE + 0x47C)

#define MC_LAT_MON_TOTAL_REG(x)           ((MC_LAT_MON0_TOTAL_REG) + (x)*0x10)

#define MC_LAT_MON_MAX_REG(x)             ((MC_LAT_MON0_MAX_REG) + (x)*0x10)
#define     MC_LAT_MON_MAX_LAT_MAX_MASK               0x0000FFFF
#define     MC_LAT_MON_MAX_LAT_MAX_SHIFT                    0

#define MC_LAT_MON_ACCESS_REG(x)          ((MC_LAT_MON0_ACCESS_REG) + (x)*0x10)
#define     MC_LAT_MON_ACCESS_LAT_ACCESS_MASK         0x0FFFFFFF
#define     MC_LAT_MON_ACCESS_LAT_ACCESS_SHIFT              0

#define MC_LAT_MON_WORDS_REG(x)           ((MC_LAT_MON0_WORDS_REG) + (x)*0x10)

#define MC_EVENT_SEL_REG                     (DDR_BASE + 0x500)
#define     MC_EVENT_SEL_EVENT_SEL2_MASK              0x001F0000
#define     MC_EVENT_SEL_EVENT_SEL2_SHIFT                  16
#define     MC_EVENT_SEL_EVENT_SEL1_MASK              0x00001F00
#define     MC_EVENT_SEL_EVENT_SEL1_SHIFT                   8
#define     MC_EVENT_SEL_EVENT_SEL0_MASK              0x0000001F
#define     MC_EVENT_SEL_EVENT_SEL0_SHIFT                   0

#define MC_EVENT_CTL_REG                     (DDR_BASE + 0x504)
#define     MC_EVENT_CTL_EVENT_TIM_SCALE_MASK         0x000F0000
#define     MC_EVENT_CTL_EVENT_TIM_SCALE_SHIFT             16
#define     MC_EVENT_CTL_EVENT_TIM_EN2_MASK           0x00000400
#define     MC_EVENT_CTL_EVENT_TIM_EN2_SHIFT               10
#define     MC_EVENT_CTL_EVENT_TIM_STOP_MASK          0x00000200
#define     MC_EVENT_CTL_EVENT_TIM_STOP_SHIFT               9
#define     MC_EVENT_CTL_EVENT_TIM_EN_MASK            0x00000100
#define     MC_EVENT_CTL_EVENT_TIM_EN_SHIFT                 8
#define     MC_EVENT_CTL_EVENT_CNT2_EN_MASK           0x00000004
#define     MC_EVENT_CTL_EVENT_CNT2_EN_SHIFT                2
#define     MC_EVENT_CTL_EVENT_CNT1_EN_MASK           0x00000002
#define     MC_EVENT_CTL_EVENT_CNT1_EN_SHIFT                1
#define     MC_EVENT_CTL_EVENT_CNT0_EN_MASK           0x00000001
#define     MC_EVENT_CTL_EVENT_CNT0_EN_SHIFT                0

#define MC_EVENT_TIM_REG                     (DDR_BASE + 0x508)

#define MC_EVENT_CNT0_REG                    (DDR_BASE + 0x510)
#define MC_EVENT_CNT1_REG                    (DDR_BASE + 0x514)
#define MC_EVENT_CNT2_REG                    (DDR_BASE + 0x518)




#define MC_DBG_ADDR0_REG                     (DDR_BASE + 0x600)
#define MC_DBG_LOG0_REG                      (DDR_BASE + 0x604)
#define MC_DBG_ADDR1_REG                     (DDR_BASE + 0x608)
#define MC_DBG_LOG1_REG                      (DDR_BASE + 0x60C)
#define MC_DBG_ADDR2_REG                     (DDR_BASE + 0x610)
#define MC_DBG_LOG2_REG                      (DDR_BASE + 0x614)
#define MC_DBG_ADDR3_REG                     (DDR_BASE + 0x618)
#define MC_DBG_LOG3_REG                      (DDR_BASE + 0x61C)

#define MC_DBG_ADDR_REG(x)                ((MC_DBG_ADDR0_REG) + (x)*0x08)
#define     MC_DBG_ADDR_ROW_MASK                      0x3FFF0000
#define     MC_DBG_ADDR_ROW_SHIFT                          16
#define     MC_DBG_ADDR_BANK_MASK                     0x00003000
#define     MC_DBG_ADDR_BANK_SHIFT                         12
#define     MC_DBG_ADDR_COL_MASK                      0x000003FF
#define     MC_DBG_ADDR_COL_SHIFT                           0

#define MC_DBG_LOG_REG(x)                 ((MC_DBG_LOG0_REG) + (x)*0x08)
#define     MC_DBG_LOG_CNT_MASK                       0x00FF0000
#define     MC_DBG_LOG_CNT_SHIFT                           16
#define     MC_DBG_LOG_SEQUENCE_MASK                  0x00000F00
#define     MC_DBG_LOG_SEQUENCE_SHIFT                       8
#define     MC_DBG_LOG_MASTER_MASK                    0x0000003F
#define     MC_DBG_LOG_MASTER_SHIFT                         0

#define MC_DBG_CTL_REG                       (DDR_BASE + 0x620)
#define     MC_DBG_CTL_LOG_LOCK3_MASK                 0x00004000
#define     MC_DBG_CTL_LOG_LOCK3_SHIFT                     14
#define     MC_DBG_CTL_DBG_EN3_MASK                   0x00003000
#define     MC_DBG_CTL_DBG_EN3_SHIFT                       12
#define     MC_DBG_CTL_LOG_LOCK2_MASK                 0x00000400
#define     MC_DBG_CTL_LOG_LOCK2_SHIFT                     10
#define     MC_DBG_CTL_DBG_EN2_MASK                   0x00000300
#define     MC_DBG_CTL_DBG_EN2_SHIFT                        8
#define     MC_DBG_CTL_LOG_LOCK1_MASK                 0x00000040
#define     MC_DBG_CTL_LOG_LOCK1_SHIFT                      6
#define     MC_DBG_CTL_DBG_EN1_MASK                   0x00000030
#define     MC_DBG_CTL_DBG_EN1_SHIFT                        4
#define     MC_DBG_CTL_LOG_LOCK0_MASK                 0x00000004
#define     MC_DBG_CTL_LOG_LOCK0_SHIFT                      2
#define     MC_DBG_CTL_DBG_EN0_MASK                   0x00000003
#define     MC_DBG_CTL_DBG_EN0_SHIFT                        0


#endif /* #if (CHIP_REV == REV_A_TRINITY) */


/****************/
/* Deinterlacer */
/****************/
#define DNT_BASE         (ASX1_BASE + 0x50000)

#define DNT_CFG_REG                                         (DNT_BASE + 0x00)
#define DNT_PIC_SIZE_REG                                    (DNT_BASE + 0x04)
#define DNT_PITCH_REG                                       (DNT_BASE + 0x08)
#define DNT_PBUF_SADDR_TOP_LUM_REG                          (DNT_BASE + 0x0C)
#define DNT_PBUF_SADDR_BOT_LUM_REG                          (DNT_BASE + 0x10)
#define DNT_CBUF_SADDR_LUM_REG                              (DNT_BASE + 0x14)
#define DNT_NBUF_SADDR_LUM_REG                              (DNT_BASE + 0x18)
#define DNT_WBUF_SADDR_LUM_REG                              (DNT_BASE + 0x1C)
#define DNT_PBUF_SADDR_CHR_REG                              (DNT_BASE + 0x20)
#define DNT_CBUF_SADDR_CHR_REG                              (DNT_BASE + 0x24)
#define DNT_NBUF_SADDR_CHR_REG                              (DNT_BASE + 0x28)
#define DNT_WBUF_SADDR_CHR_REG                              (DNT_BASE + 0x2C)
#define DNT_MCI_APS_CTRL_REG                                (DNT_BASE + 0x30)
#define    DNT_MCI_FORCED_STILL_TH0_MASK                           0x0000001F
#define    DNT_MCI_FORCED_STILL_TH0_SHIFT                                 0
#define    DNT_MCI_FORCED_STILL_TH1_MASK                           0x000003E0
#define    DNT_MCI_FORCED_STILL_TH1_SHIFT                                 5
#define    DNT_APS_FORCED_SMALL_TH0_MASK                           0x00007C00
#define    DNT_MCI_FORCED_SMALL_TH0_SHIFT                                10
#define DNT_EDI_CTRL0_REG                                   (DNT_BASE + 0x34)
#define    DNT_EDI_NBR_MISMATCH_DIFF_MASK                          0x0000001F
#define    DNT_EDI_NBR_MISMATCH_DIFF_SHIFT                                 0
#define    DNT_EDI_LOW_MISMATCH_VAL_MASK                           0x000003E0
#define    DNT_EDI_LOW_MISMATCH_VAL_SHIFT                                  5
#define    DNT_EDI_HIGH_MISMATCH_VAL_MASK                          0x0001FC00
#define    DNT_EDI_HIGH_MISMATCH_VAL_SHIFT                                10
#define    DNT_EDI_MISMATCH_SLOPE_DIFF_MASK                        0x001E0000
#define    DNT_EDI_MISMATCH_SLOPE_DIFF_SHIFT                              17
#define    DNT_EDI_SEL0_MISMATCH_VAL_MASK                          0x0FE00000
#define    DNT_EDI_SEL0_MISMATCH_VAL_SHIFT                                21
#define    DNT_EDI_QUAD_DIR_DIST_MASK                              0xF0000000
#define    DNT_EDI_QUAD_DIR_DIST_SHIFT                                    28
#define DNT_EDI_CTRL1_REG                                   (DNT_BASE + 0x38)
#define    DNT_EDI_PEL_MIS_TH_MASK                                 0x000000FF
#define    DNT_EDI_PEL_MIS_TH_SHIFT                                       0
#define    DNT_EDI_FORCED_SLOPE_MASK                               0x00001F00
#define    DNT_EDI_FORCED_SLOPE_SHIFT                                     8
#define    DNT_EDI_FORCED_MISMATCH_MASK                            0x0003E000
#define    DNT_EDI_FORCED_MISMATCH_SHIFT                                 13
#define    DNT_EDI_CANDIDATE_BOUND_MASK                            0x00FC0000
#define    DNT_EDI_CANDIDATE_BOUND_SHIFT                                 18
#define    DNT_EDI_FORCED_EIDX_MASK                                0x3F000000
#define    DNT_EDI_FORCED_EIDX_SHIFT                                     24
#define DNT_EDI_CTRL2_REG                                   (DNT_BASE + 0x3C)
#define    DNT_EDI_MISMATCH_SLOPE_NBR_MASK                         0x0000001F
#define    DNT_EDI_MISMATCH_SLOPE_NBR_SHIFT                               0
#define    DNT_EDI_MISMATCH_TYPE_MASK                              0x00000060
#define    DNT_EDI_MISMATCH_TYPE_SHIFT                                    5
#define DNT_APS_CTRL_REG                                    (DNT_BASE + 0x40)
#define    DNT_APS_MOTION_TH_MASK                                  0x0000001F
#define    DNT_APS_MOTION_TH_SHIFT                                        0
#define DNT_FI_DIFF_REG                                     (DNT_BASE + 0x44)
#define    DNT_FI_DIFF_MASK                                        0x03FFFFFF
#define    DNT_FI_DIFF_SHIFT                                              0
#define DNT_FDIFF_REG                                       (DNT_BASE + 0x48)
#define    DNT_FDIFF_MASK                                          0x03FFFFFF
#define    DNT_FDIFF_SHIFT                                                0
#define DNT_VIS_COMB_REG                                    (DNT_BASE + 0x4C)
#define DNT_MCI_PAR_RADDR0_REG                              (DNT_BASE + 0x50)
#define DNT_MCI_PAR_RADDR1_REG                              (DNT_BASE + 0x54)
#define DNT_MCI_PAR_WADDR_REG                               (DNT_BASE + 0x58)
#define DNT_APS_PAR_RADDR0_REG                              (DNT_BASE + 0x5C)
#define DNT_APS_PAR_RADDR1_REG                              (DNT_BASE + 0x60)
#define DNT_APS_PAR_WADDR_REG                               (DNT_BASE + 0x64)
#define DNT_MAI_PAR_RADDR0_REG                              (DNT_BASE + 0x68)
#define DNT_MAI_PAR_RADDR1_REG                              (DNT_BASE + 0x6C)
#define DNT_MAI_PAR_WADDR_REG                               (DNT_BASE + 0x70)
#define DNT_SLICE_INFO_REG                                  (DNT_BASE + 0x74)
#define DNT_START_REG                                       (DNT_BASE + 0x78)
#define DNT_INTR_ENABLE_REG                                 (DNT_BASE + 0x7C)
#define DNT_INTR_STATUS_REG                                 (DNT_BASE + 0x80)
#define DNT_SOFT_RESET_REG                                  (DNT_BASE + 0x84)

#define DNT_THR_RAM(x)                      (DNT_BASE + 0x1000 + ((x)*0x100))


/**************************/
/* Display Refresh Module */
/**************************/

/********************/
/* DRM BASE ADDRESS */
/********************/
#define DRM_BASE_0       (ASX1_BASE + 0x60000)
#define DRM_BASE_1       (ASX1_BASE + 0x70000)
#define DRM_VS_BASE_0    0x200
#define DRM_VS_BASE_1    0x300
/* DRM Scaler Coef */
#define DRM_SCL_BASE_0    0x2000
#define DRM_SCL_BASE_1    0x3000

/*--------------------------------**
** x: Unit number. 0-DRM0; 1-DRM1 **
** y: Video Scaler. 0-V0;1-V1     **
** z: Phase number. 0~64          **
**--------------------------------*/
#define CNXT_DRM_NUM_UNITS 2
#define CNXT_DRM_UNIT_HD 0
#define CNXT_DRM_UNIT_SD 1
#define CNXT_DRM_NUM_VS 2
#define CNXT_DRM_NUM_BLENDERS  3
#define CNXT_DRM_NUM_LINE_INTE 4 

#define DRM_BASE(x)           (((x)==CNXT_DRM_UNIT_HD)?DRM_BASE_0:DRM_BASE_1)
#define DRM_VS_BASE(y)        (((y)==0)?DRM_VS_BASE_0:DRM_VS_BASE_1)
#define DRM_VS_BASE_INDEX(y)  (((y)==0)?128:192)
#define DRM_SCL_BASE(y)       (((y)==0)?DRM_SCL_BASE_0:DRM_SCL_BASE_1)
#define DRM_SCL_BASE_INDEX(y) (((y)==0)?2048:3072)
#define DRM_SCALE_VS_MULT   0x1000  /* (4096) */
#define DRM_SCALE_VS_SHIFT  12      /* left shift 12 bit is multiply of DRM_SCALE_MULT */ 
#define DRM_SCALE_OSD_MULT  0x4000  /* (2 ^ 14) */
#define DRM_SCALE_OSD_SHIFT 14      /* left shift 12 bit is multiply of DRM_SCALE_MULT */ 

#define DRM_REG_MASK 0xffffffff

/*******************************************************/
/* Minimum region resolutions supported by each plane  */
/*******************************************************/
#define CNXT_DRM_RGN_SIZE_NO_MIN 1
#define CNXT_DRM_VID_MIN_WIDTH   12
#define CNXT_DRM_VID_MIN_HEIGHT  6
#define CNXT_DRM_OSD_MIN_WIDTH   2 /* @@@SG Was 8 */
#define CNXT_DRM_OSD_MIN_HEIGHT  2 /* @@@SG Was 4 */

/*************************************************************/
/* Alignment requirement for region stride and data address  */
/*************************************************************/
#define CNXT_DRM_RGN_STRIDE_ADDR_ALIGNMENT 8

#ifndef __ASSEMBLY__
/* DRM planes */
typedef enum
{
    CNXT_DRM_PLANE_V0 = 0,
    CNXT_DRM_PLANE_V1,
    CNXT_DRM_PLANE_OSD0,
    CNXT_DRM_PLANE_GPP0,  
    CNXT_DRM_PLANE_CURSOR,
    CNXT_DRM_PLANE_VBI,
    CNXT_DRM_PLANE_LAST = CNXT_DRM_PLANE_VBI,
    CNXT_DRM_PLANE_DONT_CARE
} CNXT_DRM_PLANE;
#endif /* __ASSEMBLY__ */

/* used for blenders configuration*/
#define DRM_PLANE_VC    0
#define DRM_PLANE_V1    1
#define DRM_PLANE_OSD   2
#define DRM_PLANE_GPP   3
#define DRM_PLANE_BLD   7

/******************************/
/* OSD Header type defintions */
/******************************/
#ifndef __ASSEMBLY__
typedef struct _CNXT_OSDHEADER {
        struct _CNXT_OSDHEADER   *pNextOsd;
        HW_DWORD         dwXStartWidth;
        HW_DWORD         dwImgWH;
        HW_DWORD         dwAddr;
        HW_DWORD         dwStrideMisc;
        HW_DWORD         dwYPosRegionAlpha;
        HW_DWORD         dwScaleFactors;
        HW_DWORD         dwPaletteAddr;
} CNXT_OSDHEADER;
#endif /* __ASSEMBLY__ */

/*************************************/
/* Next OSD Pointer flags and macros */
/*************************************/
#define OSD_HEADER_ALIGNMENT                     8
#define OSD_NEXT_ADDR_MASK                       0x1FFFFFFF
#define OSD_NEXT_ADDR_SHIFT                      0                                 

/**********************************/
/*  XStartWidth flags and macros  */
/**********************************/
#define XDISP_START_MASK                         0x00001FFF
#define XDISP_START_SHIFT                        0
#define XDISP_WIDTH_MASK                         0x1FFF0000
#define XDISP_WIDTH_SHIFT                        16
#define XDISP_ALPHA_BL1_SEL1_MASK                0x0000C000
#define XDISP_ALPHA_BL1_SEL1_SHIFT               14
#define     XDISP_ALPHA_BL1_SEL1_V0VC            (0UL<<XDISP_ALPHA_BL1_SEL1_SHIFT)
#define     XDISP_ALPHA_BL1_SEL1_V1              (1UL<<XDISP_ALPHA_BL1_SEL1_SHIFT)
#define     XDISP_ALPHA_BL1_SEL1_OSD             (2UL<<XDISP_ALPHA_BL1_SEL1_SHIFT)
#define     XDISP_ALPHA_BL1_SEL1_GPP             (3UL<<XDISP_ALPHA_BL1_SEL1_SHIFT)
#define XDISP_ALPHA_BL1_SEL0_MASK                0xC0000000
#define XDISP_ALPHA_BL1_SEL0_SHIFT               30
#define     XDISP_ALPHA_BL1_SEL0_V0VC            (0UL<<XDISP_ALPHA_BL1_SEL0_SHIFT)
#define     XDISP_ALPHA_BL1_SEL0_V1              (1UL<<XDISP_ALPHA_BL1_SEL0_SHIFT)
#define     XDISP_ALPHA_BL1_SEL0_OSD             (2UL<<XDISP_ALPHA_BL1_SEL0_SHIFT)
#define     XDISP_ALPHA_BL1_SEL0_GPP             (3UL<<XDISP_ALPHA_BL1_SEL0_SHIFT)

#define XSTART(x,off)                           (((x)<<1)+(off))
#define YPOS(y,off)                             ((y)+(off))

#define MAKE_XSTARTWIDTH(x,w,bl1_sel1,bl1_sel0)    (0 |                                            \
                        (((x) << XDISP_START_SHIFT) & XDISP_START_MASK) |                          \
                        (((w) << XDISP_WIDTH_SHIFT) & XDISP_WIDTH_MASK) |                          \
                        (((bl1_sel1) << XDISP_ALPHA_BL1_SEL1_SHIFT) & XDISP_ALPHA_BL1_SEL1_MASK) | \
                        (((bl1_sel0) << XDISP_ALPHA_BL1_SEL0_SHIFT) & XDISP_ALPHA_BL1_SEL0_MASK) )

/****************************/
/* Image Height and Widths  */
/****************************/
#define IMG_WIDTH_MASK                          0x000007FF
#define IMG_WIDTH_SHIFT                         0
#define IMG_HEIGHT_MASK                         0x07FF0000
#define IMG_HEIGHT_SHIFT                        16
#define IMG_ALPHA_BL2_VALUE_MASK                0x00008000
#define IMG_ALPHA_BL2_VALUE_SHIFT               15
#define     IMG_ALPHA_BL2_VALUE_FIRST           (1UL<<IMG_ALPHA_BL2_VALUE_SHIFT)
#define     IMG_ALPHA_BL2_VALUE_SECOND          (0UL<<IMG_ALPHA_BL2_VALUE_SHIFT)
#define IMG_ALPHA_BL2_SEL_MASK                  0xE0000000
#define IMG_ALPHA_BL2_SEL_SHIFT                 29

#define MAKE_IMGWH(w,h,bl2_first,IMG)    (0 |                                                     \
                        (((w) << IMG_WIDTH_SHIFT) & IMG_WIDTH_MASK) |                             \
                        (((h) << IMG_HEIGHT_SHIFT) & IMG_HEIGHT_MASK) |                           \
                        ((bl2_first) ? IMG_ALPHA_BL2_VALUE_FIRST : IMG_ALPHA_BL2_VALUE_SECOND)  | \
                        (((IMG) << IMG_ALPHA_BL2_SEL_SHIFT) & IMG_ALPHA_BL2_SEL_MASK) )

/*********************************************************************************/
/* Graphics Data Memory Address, must be doubleword_aligned(low 3 bits are 000)  */
/*********************************************************************************/
#define GFX_DATA_ADDR_MASK                       0x1FFFFFFF
#define GFX_DATA_ADDR_SHIFT                      0

/******************************/
/* Line Stride and Bit Fields */
/******************************/
#define MISC_LINE_STRIDE_MASK                    0x0000FFFF
#define MISC_LINE_STRIDE_SHIFT                   0
/* PIX_TYPE include the type, color, pixel alpha select and pix format select bit 16 ~ 20 */
#define MISC_PIX_TYPE_MASK                       0x001F0000
#define MISC_PIX_TYPE_SHIFT                      16

#define MISC_PAL_INDEX_MASK                      0x00600000
#define MISC_PAL_INDEX_SHIFT                     21

#define MISC_ALPHA_BL3_SEL_MASK                  0x0E000000
#define MISC_ALPHA_BL3_SEL_SHIFT                 25
#define MISC_ALPHA_BL3_VALUE_MASK                0x80000000
#define MISC_ALPHA_BL3_VALUE_SHIFT               31
#define     MISC_ALPHA_BL3_VALUE_FIRST           (1UL<<MISC_ALPHA_BL3_VALUE_SHIFT)
#define     MISC_ALPHA_BL3_VALUE_SECOND          (0UL<<MISC_ALPHA_BL3_VALUE_SHIFT)

/* the flags used in macro MAKE_STRIDE_FLAGS */
#define MISC_PAL_LOAD_NEW                        0x00800000
#define MISC_FF_ENABLE                           0x01000000
#define MISC_ALPHA_TOP_VIDEO                     0x10000000
#define MISC_ALPHA_FORCE_REGION                  0x20000000
#define MISC_ALPHA_BOTH_VIDEO                    0x40000000

/* Pixel type defintions used in Line Stride and bit Fields */
#define BPP4ARGBPAL                 0x00
#define BPP8ARGBPAL                 0x01
#define BPP16ARGBPAL4444            0x02
#define BPP16ARGBPAL1555            0x12
#define BPP4AYCCPAL                 0x04
#define BPP8AYCCPAL                 0x05
#define BPP16AYCC4444               0x06
#define BPP16AYCC2644               0x16
#define BPP16RGBPAL565              0x0A
#define BPP16YCC655                 0x0E
#define BPP32ARGBPAL8888            0x03
#define BPP32AYCC8888               0x07

#define MAKE_STRIDE_FLAGS(stride,pixtype,palIndex,bl3_sel,bBl3_first,flags)    (0 |            \
                        (((stride) << MISC_LINE_STRIDE_SHIFT) & MISC_LINE_STRIDE_MASK) |       \
                        (((pixtype) << MISC_PIX_TYPE_SHIFT) & MISC_PIX_TYPE_MASK) |            \
                        (((palIndex) << MISC_PAL_INDEX_SHIFT) & MISC_PAL_INDEX_MASK)  |        \
                        (((bl3_sel) << MISC_ALPHA_BL3_SEL_SHIFT) & MISC_ALPHA_BL3_SEL_MASK)  | \
                        ((bBl3_first) ? MISC_ALPHA_BL3_VALUE_FIRST : MISC_ALPHA_BL3_VALUE_SECOND) | (flags) )

/*******************************/
/* Y Position and Region Alpha */
/*******************************/
#define YDISP_START_MASK                         0x000007FF
#define YDISP_START_SHIFT                        0
#define YDISP_LAST_MASK                          0x007FF000
#define YDISP_LAST_SHIFT                         12
#define YDISP_ALPHA_REGION_MASK                  0xFF000000
#define YDISP_ALPHA_REGION_SHIFT                 24

#define MAKE_YPOS(start, last, region_alpha) (((start) & YDISP_START_MASK) |         \
                                  (((last) << YDISP_LAST_SHIFT) & YDISP_LAST_MASK) | \
                                  (((region_alpha) << YDISP_ALPHA_REGION_SHIFT) & YDISP_ALPHA_REGION_MASK))

/*****************/
/* Scale Factors */
/*****************/
#define XSCALE_MASK                               0x0000FFFF
#define XSCALE_SHIFT                              0
#define YSCALE_MASK                               0xFFFF0000
#define YSCALE_SHIFT                              16

#define MAKE_SCALEFACTORS(scale_x, scale_y) ((((scale_x) << XSCALE_SHIFT ) & XSCALE_MASK) | \
                                             (((scale_y) << YSCALE_SHIFT ) & YSCALE_MASK))  

/*******************/
/* Palette Address */
/*******************/
#define PALETTE_ADDR_MASK                         0x1FFFFFFF

/* Red/Green/Blue or Y/Cb/Cr masks and shifts for DRM palette entries */
#define     DRMPAL_R_OR_Y_MASK                    0x000000FF
#define     DRMPAL_R_OR_Y_SHIFT                   0
#define     DRMPAL_G_OR_CB_MASK                   0x0000FF00
#define     DRMPAL_G_OR_CB_SHIFT                  8
#define     DRMPAL_B_OR_CR_MASK                   0x00FF0000
#define     DRMPAL_B_OR_CR_SHIFT                  16
#define     DRMPAL_ALPHA_MASK                     0xFF000000
#define     DRMPAL_ALPHA_SHIFT                    24

/*****************/
/* DRM Registers */
/*****************/
#define DRM_CONTROL_REG(x)                         (DRM_BASE(x) + 0x000)
#define DRM_CONTROL_INDEX                          0
#define     DRM_CONTROL_PLANES_MASK                0x000003ff
#define     DRM_CONTROL_VS0_ENABLE_SHIFT           0
#define     DRM_CONTROL_VS0_ENABLE_MASK            0x00000001
#define         DRM_CONTROL_VS0_ENABLE             (1UL<<DRM_CONTROL_VS0_ENABLE_SHIFT)
#define         DRM_CONTROL_VS0_DISABLE            (0UL<<DRM_CONTROL_VS0_ENABLE_SHIFT)
#define     DRM_CONTROL_VS0_SW_SHIFT               1
#define     DRM_CONTROL_VS0_SW_MASK                0x00000002  
#define         DRM_CONTROL_VS0_SW_ONLY            (1UL<<DRM_CONTROL_VS0_SW_SHIFT)
#define         DRM_CONTROL_VS0_SW_HW              (0UL<<DRM_CONTROL_VS0_SW_SHIFT)
#define     DRM_CONTROL_VS1_ENABLE_SHIFT           2
#define     DRM_CONTROL_VS1_ENABLE_MASK            0x00000004
#define         DRM_CONTROL_VS1_ENABLE             (1UL<<DRM_CONTROL_VS1_ENABLE_SHIFT)
#define         DRM_CONTROL_VS1_DISABLE            (0UL<<DRM_CONTROL_VS1_ENABLE_SHIFT)
#define     DRM_CONTROL_VS1_SW_SHIFT               3
#define     DRM_CONTROL_VS1_SW_MASK                0x00000008
#define         DRM_CONTROL_VS1_SW_ONLY            (1UL<<DRM_CONTROL_VS1_SW_SHIFT)
#define         DRM_CONTROL_VS1_SW_HW              (0UL<<DRM_CONTROL_VS1_SW_SHIFT)
#define     DRM_CONTROL_GPP0_ENABLE_SHIFT          4
#define     DRM_CONTROL_GPP0_ENABLE_MASK           0x00000010
#define         DRM_CONTROL_GPP0_ENABLE            (1UL<<DRM_CONTROL_GPP0_ENABLE_SHIFT)
#define         DRM_CONTROL_GPP0_DISABLE           (0UL<<DRM_CONTROL_GPP0_ENABLE_SHIFT)
#define     DRM_CONTROL_VBI_ENABLE_SHIFT           6
#define     DRM_CONTROL_VBI_ENABLE_MASK            0x00000040
#define         DRM_CONTROL_VBI_ENABLE             (1UL<<DRM_CONTROL_VBI_ENABLE_SHIFT)
#define         DRM_CONTROL_VBI_DISABLE            (0UL<<DRM_CONTROL_VBI_ENABLE_SHIFT)
#define     DRM_CONTROL_CRS_ENABLE_SHIFT           7
#define     DRM_CONTROL_CRS_ENABLE_MASK            0x00000080
#define         DRM_CONTROL_CRS_ENABLE             (1UL<<DRM_CONTROL_CRS_ENABLE_SHIFT)
#define         DRM_CONTROL_CRS_DISABLE            (0UL<<DRM_CONTROL_CRS_ENABLE_SHIFT)
#define     DRM_CONTROL_TTX_ENABLE_SHIFT           8
#define     DRM_CONTROL_TTX_ENABLE_MASK            0x00000100
#define         DRM_CONTROL_TTX_ENABLE             (1UL<<DRM_CONTROL_TTX_ENABLE_SHIFT)
#define         DRM_CONTROL_TTX_DISABLE            (0UL<<DRM_CONTROL_TTX_ENABLE_SHIFT)
#define     DRM_CONTROL_SAR_ENABLE_SHIFT           9
#define     DRM_CONTROL_SAR_ENABLE_MASK            0x00000200
#define         DRM_CONTROL_SAR_ENABLE             (1UL<<DRM_CONTROL_SAR_ENABLE_SHIFT)
#define         DRM_CONTROL_SAR_DISABLE            (0UL<<DRM_CONTROL_SAR_ENABLE_SHIFT)
#define     DRM_CONTROL_TVPROG_SHIFT               16
#define     DRM_CONTROL_TVPROG_MASK                0x00010000
#define         DRM_CONTROL_TVPROG_P               (1UL<<DRM_CONTROL_TVPROG_SHIFT)
#define         DRM_CONTROL_TVPROG_I               (0UL<<DRM_CONTROL_TVPROG_SHIFT)
#define     DRM_CONTROL_FLD0_BOTTOM_SHIFT          17
#define     DRM_CONTROL_FLD0_BOTTOM_MASK           0x00020000
#define         DRM_CONTROL_FLD0_BOTTOM            (1UL<<DRM_CONTROL_FLD0_BOTTOM_SHIFT)
#define         DRM_CONTROL_FLD0_TOP               (0UL<<DRM_CONTROL_FLD0_BOTTOM_SHIFT)
#define     DRM_CONTROL_ENC_CLK_SHIFT              18
#define     DRM_CONTROL_ENC_CLK_MASK               0x00040000
#define         DRM_CONTROL_ENC_CLK_SAME           (1UL<<DRM_CONTROL_ENC_CLK_SHIFT)
#define         DRM_CONTROL_ENC_CLK_DOUBLE         (0UL<<DRM_CONTROL_ENC_CLK_SHIFT)
#if ISTRINITYREVA
#define     DRM_CONTROL_PAL_NTSC_SHIFT             19
#define     DRM_CONTROL_PAL_NTSC_MASK              0x00080000
#define         DRM_CONTROL_PAL                    (1UL<<DRM_CONTROL_PAL_NTSC_SHIFT)
#define         DRM_CONTROL_NTSC                   (0UL<<DRM_CONTROL_PAL_NTSC_SHIFT)
#define     DRM_CONTROL_YCC_HD_SHIFT               20
#define     DRM_CONTROL_YCC_HD_MASK                0x00100000
#define         DRM_CONTROL_YCC_HD                 (1UL<<DRM_CONTROL_YCC_HD_SHIFT)
#define         DRM_CONTROL_YCC_SD                 (0UL<<DRM_CONTROL_YCC_HD_SHIFT)
#else
/* revB and beyond */
#define     DRM_CONTROL_YCC_BYPASS_SHIFT           20
#define     DRM_CONTROL_YCC_BYPASS_MASK            0x00100000
#define     DRM_CONTROL_LINE_CNT_RST_SHIFT         22
#define     DRM_CONTROL_LINE_CNT_RST_MASK          0x00C00000
#define     DRM_CONTROL_EXT_DENC_SELECT_SHIFT      24
#define     DRM_CONTROL_EXT_DENC_SELECT_MASK       0x01000000
/* revC and beyond */
#define     DRM_CONTROL_GXA_AUX_SLCT_SHIFT         25
#define     DRM_CONTROL_GXA_AUX_SLCT_MASK          0x02000000
#define     DRM_CONTROL_AUX_FLD0_BOTTOM_SHIFT      27
#define     DRM_CONTROL_AUX_FLD0_BOTTOM_MASK       0x08000000
#endif


#define DRM_SCREEN_ACTIVE_X_REG(x)                 (DRM_BASE(x) + 0x4)
#define DRM_AUX_SCREEN_ACTIVE_X_REG                (DRM_BASE(0) + 0xC0) /* rev C */
#define DRM_SCREEN_ACTIVE_X_INDEX                  1
#define     DRM_SCREEN_ACTIVE_X_FIRST_SHIFT        0
#define     DRM_SCREEN_ACTIVE_X_FIRST_MASK         0x0000ffff
#define     DRM_SCREEN_ACTIVE_X_LAST_SHIFT         16
#define     DRM_SCREEN_ACTIVE_X_LAST_MASK          0xffff0000

#define DRM_SCREEN_ACTIVE_Y_REG(x)                 (DRM_BASE(x) + 0x8)
#define DRM_AUX_SCREEN_ACTIVE_Y_REG                (DRM_BASE(0) + 0xC4) /* rev C */
#define DRM_SCREEN_ACTIVE_Y_INDEX                  2
#define     DRM_SCREEN_ACTIVE_Y_FIRST_SHIFT        0
#define     DRM_SCREEN_ACTIVE_Y_FIRST_MASK         0x0000ffff
#define     DRM_SCREEN_ACTIVE_Y_LAST_SHIFT         16
#define     DRM_SCREEN_ACTIVE_Y_LAST_MASK          0xffff0000

#define DRM_BCKGND_COLOR_REG(x)                    (DRM_BASE(x) + 0xC)
#define DRM_BCKGND_COLOR_INDEX                     3
#define     DRM_BCKGND_COLOR_MASK                  0x00FFFFFF
#define     DRM_BCKGND_COLOR_Y_SHIFT               0
#define     DRM_BCKGND_COLOR_Y_MASK                0x000000ff
#define     DRM_BCKGND_COLOR_CB_SHIFT              8
#define     DRM_BCKGND_COLOR_CB_MASK               0x0000ff00
#define     DRM_BCKGND_COLOR_CR_SHIFT              16
#define     DRM_BCKGND_COLOR_CR_MASK               0x00ff0000

#define DRM_INT_ENABLE_REG(x)                      (DRM_BASE(x) + 0x10)
#define DRM_INT_ENABLE_INDEX                       4
#define     DRM_INT_ENABLE_ALL_SHIFT               16
#define     DRM_INT_ENABLE_ALL_MASK                0x00ff0000
#define     DRM_INT_ENABLE_LINE0_SHIFT             16
#define     DRM_INT_ENABLE_LINE0_MASK              0x00010000
#define     DRM_INT_ENABLE_LINE1_SHIFT             17
#define     DRM_INT_ENABLE_LINE1_MASK              0x00020000
#define     DRM_INT_ENABLE_LINE2_SHIFT             18
#define     DRM_INT_ENABLE_LINE2_MASK              0x00040000
#define     DRM_INT_ENABLE_LINE3_SHIFT             19
#define     DRM_INT_ENABLE_LINE3_MASK              0x00080000
#define     DRM_INT_ENABLE_VSYNC_FLD0_SHIFT        20
#define     DRM_INT_ENABLE_VSYNC_FLD0_MASK         0x00100000
#define     DRM_INT_ENABLE_VSYNC_FLD1_SHIFT        21
#define     DRM_INT_ENABLE_VSYNC_FLD1_MASK         0x00200000
#define     DRM_INT_ENABLE_PIX_ACT_LAST_SHIFT      22
#define     DRM_INT_ENABLE_PIX_ACT_LAST_MASK       0x00400000
#define     DRM_INT_ENABLE_ERROR_SHIFT             23
#define     DRM_INT_ENABLE_ERROR_MASK              0x00800000

#define DRM_INT_STATUS_REG(x)                          (DRM_BASE(x) + 0x14)
#define DRM_INT_STATUS_INDEX                           5 
#define     DRM_INT_STATUS_CURRENT_DISPLAY_LINE_SHIFT  0
#define     DRM_INT_STATUS_CURRENT_DISPLAY_LINE_MASK   0x00000fff
#define     DRM_INT_STATUS_LINE0_SHIFT                 16
#define     DRM_INT_STATUS_LINE0_MASK                  0x00010000
#define     DRM_INT_STATUS_LINE1_SHIFT                 17
#define     DRM_INT_STATUS_LINE1_MASK                  0x00020000
#define     DRM_INT_STATUS_LINE2_SHIFT                 18
#define     DRM_INT_STATUS_LINE2_MASK                  0x00040000
#define     DRM_INT_STATUS_LINE3_SHIFT                 19
#define     DRM_INT_STATUS_LINE3_MASK                  0x00080000
#define     DRM_INT_STATUS_VSYNC_FLD0_SHIFT            21
#define     DRM_INT_STATUS_VSYNC_FLD0_MASK             0x00100000
#define     DRM_INT_STATUS_VSYNC_FLD1_SHIFT            21
#define     DRM_INT_STATUS_VSYNC_FLD1_MASK             0x00200000
#define     DRM_INT_STATUS_PIX_ACT_LAST_SHIFT          22
#define     DRM_INT_STATUS_PIX_ACT_LAST_MASK           0x00400000
#define     DRM_INT_STATUS_ERROR_SHIFT                 23
#define     DRM_INT_STATUS_ERROR_MASK                  0x00800000
#define     DRM_INT_STATUS_ALL_INT_MASK                0x007f0000
#define     DRM_INT_STATUS_ALL_INT_SHIFT               16

#define DRM_PROG_LINE01_REG(x)                     (DRM_BASE(x) + 0x18)
#define DRM_PROG_LINE01_INDEX                      6
#define     DRM_PROG_LINE01_LINE0_SHIFT            0
#define     DRM_PROG_LINE01_LINE0_MASK             0x00000fff
#define     DRM_PROG_LINE01_LINE1_SHIFT            16
#define     DRM_PROG_LINE01_LINE1_MASK             0x0fff0000

#define DRM_PROG_LINE23_REG(x)                     (DRM_BASE(x) + 0x1c)
#define DRM_PROG_LINE23_INDEX                      7
#define     DRM_PROG_LINE23_LINE2_SHIFT            0
#define     DRM_PROG_LINE23_LINE2_MASK             0x00000fff
#define     DRM_PROG_LINE23_LINE3_SHIFT            16
#define     DRM_PROG_LINE23_LINE3_MASK             0x0fff0000

#define DRM_SAR_REG(x)                             (DRM_BASE(x) + 0x20)
#define DRM_SAR_INDEX                              8
#define     DRM_SAR_Y_SHIFT                        0
#define     DRM_SAR_Y_MASK                         0x000000ff
#define     DRM_SAR_CB_SHIFT                       8
#define     DRM_SAR_CB_MASK                        0x0000ff00
#define     DRM_SAR_CR_SHIFT                       16
#define     DRM_SAR_CR_MASK                        0x00ff0000

#define DRM_DEBUG_REG(x)                           (DRM_BASE(x) + 0x28)
#define DRM_DEBUG_INDEX                            10
#define     DRM_DEBUG_VSYNC_CNT_SHIFT              0
#define     DRM_DEBUG_VSYNC_CNT_MASK               0x0000ffff

#define DRM_TTX_DISP_Y_REG(x)                      (DRM_BASE(x) + 0x30)
#define DRM_TTX_DISP_Y_INDEX                       12
#define     DRM_TTX_DISP_Y_FIRST_LINE_SHIFT        0
#define     DRM_TTX_DISP_Y_FIRST_LINE_MASK         0x000003ff
#define     DRM_TTX_DISP_Y_LAST_LINE_SHIFT         16
#define     DRM_TTX_DISP_Y_LAST_LINE_MASK          0x03ff0000

#define DRM_TTX_CLK_GEN_REG(x)                     (DRM_BASE(x) + 0x34)
#define DRM_TTX_CLK_GEN_INDEX                      13
#define     DRM_TTX_CLK_GEN_MULT_SHIFT             0
#define     DRM_TTX_CLK_GEN_MULT_MASK              0x00000fff
#define     DRM_TTX_CLK_GEN_DIV_SHIFT              16
#define     DRM_TTX_CLK_GEN_DIV_MASK               0x0fff0000
#define     DRM_TTX_CLK_GEN_MODE_SHIFT             31
#define     DRM_TTX_CLK_GEN_MODE_MASK              0x80000000

#define DRM_TTX_MISC_REG(x)                        (DRM_BASE(x) + 0x38)
#define DRM_TTX_MISC_INDEX                         14
#define     DRM_TTX_MISC_STRIDE_SHIFT              0
#define     DRM_TTX_MISC_STRIDE_MASK               0x00000fff
#if ISTRINITYREVA
#define     DRM_TTX_MISC_RQST_SIZE_SHIFT           12
#define     DRM_TTX_MISC_RQST_SIZE_MASK            0x000ff000
#else
/* revB and beyond */
#define     DRM_TTX_MISC_RQST_SIZE_SHIFT           14
#define     DRM_TTX_MISC_RQST_SIZE_MASK            0x000FC000
#define     DRM_TTX_MISC_MAX_REQ_SHIFT             12
#define     DRM_TTX_MISC_MAX_REQ_MASK              0x00003000
#endif

#define     DRM_TTX_MISC_AF_ENABLE_SHIFT           24
#define     DRM_TTX_MISC_AF_ENABLE_MASK            0x01000000
#define     DRM_TTX_MISC_MBUF_RST_SHIFT            25
#define     DRM_TTX_MISC_MBUF_RST_MASK             0x02000000

#define DRM_TTX_ADDR_REG(x)                        (DRM_BASE(x) + 0x3C)
#define DRM_TTX_ADDR_INDEX                         15
#define     DRM_TTX_ADDR_SHIFT                     0
#define     DRM_TTX_ADDR_MASK                      0x1fffffff

#define DRM_TTX_LINE_SKIP_FIRST_REG(x)             (DRM_BASE(x) + 0x40)
#define DRM_TTX_LINE_SKIP_FIRST_INDEX              16
#define     DRM_TTX_LINE_SKIP_FIRST_SHIFT          0
#define     DRM_TTX_LINE_SKIP_FIRST_MASK           0x00000fff

#define DRM_TTX_LINE_SKIP_REG(x)                   (DRM_BASE(x) + 0x44)
#define DRM_TTX_LINE_SKIP_INDEX                    17
#define     DRM_TTX_LINE_SKIP_SHIFT                0
#define     DRM_TTX_LINE_SKIP_MASK                 0xffffffff

#define DRM_ALPHA_REG(x)                           (DRM_BASE(x) + 0x50)
#define DRM_ALPHA_INDEX                            20
#define     DRM_ALPHA_VS0_ALPHA_SHIFT              0
#define     DRM_ALPHA_VS0_ALPHA_MASK               0x000000ff
#define     DRM_ALPHA_VS1_ALPHA_SHIFT              8
#define     DRM_ALPHA_VS1_ALPHA_MASK               0x0000ff00
#define     DRM_ALPHA_BG0_ALPHA_SHIFT              16
#define     DRM_ALPHA_BG0_ALPHA_MASK               0x00ff0000
#define     DRM_ALPHA_BG1_ALPHA_SHIFT              24
#define     DRM_ALPHA_BG1_ALPHA_MASK               0xff000000

#define DRM_BLD_DSEL_REG(x)                        (DRM_BASE(x) + 0x54)
#define DRM_BLD_DSEL_INDEX                         21
#define     DRM_BLD_DSEL_PAR_SHIFT                 0
#define     DRM_BLD_DSEL_PAR_MASK                  0x00000001
#define         DRM_BLD_DSEL_PARALLEL              (1UL<<DRM_BLD_DSEL_PAR_SHIFT)
#define         DRM_BLD_DSEL_SERIAL                (0UL<<DRM_BLD_DSEL_PAR_SHIFT)
#define     DRM_BLD_DSEL_BLD_BCKGND_SHIFT          1
#define     DRM_BLD_DSEL_BLD_BCKGND_MASK           0x00000002
#define         DRM_BLD_DSEL_BLD_BCKGND_ENABLE     (1UL<<DRM_BLD_DSEL_BLD_BCKGND_SHIFT)
#define         DRM_BLD_DSEL_BLD_BCKGND_DISABLE    (0UL<<DRM_BLD_DSEL_BLD_BCKGND_SHIFT)
#define     DRM_BLD_DSEL_BLD2_ALPHA_SHIFT          2
#define     DRM_BLD_DSEL_BLD2_ALPHA_MASK           0x00000004
#define         DRM_BLD_DSEL_BLD2_ALPHA_1          (1UL<<DRM_BLD_DSEL_BLD2_ALPHA_SHIFT)
#define         DRM_BLD_DSEL_BLD2_ALPHA_0          (0UL<<DRM_BLD_DSEL_BLD2_ALPHA_SHIFT)
#define     DRM_BLD_DSEL_BLD3_ALPHA_SHIFT          3
#define     DRM_BLD_DSEL_BLD3_ALPHA_MASK           0x00000008
#define         DRM_BLD_DSEL_BLD3_ALPHA_0          (1UL<<DRM_BLD_DSEL_BLD3_ALPHA_SHIFT)
#define         DRM_BLD_DSEL_BLD3_ALPHA_1          (0UL<<DRM_BLD_DSEL_BLD3_ALPHA_SHIFT)
#define     DRM_BLD_DSEL_VS_COMP_MODE_SHIFT        4
#define     DRM_BLD_DSEL_VS_COMP_MODE_MASK         0x00000010
#define         DRM_BLD_DSEL_VS_COMP_MODE          (1UL<<DRM_BLD_DSEL_VS_COMP_MODE_SHIFT)
#define         DRM_BLD_DSEL_VS_SEPA_MODE          (0UL<<DRM_BLD_DSEL_VS_COMP_MODE_SHIFT)
#define     DRM_BLD_DSEL_VS_TOP_SEL_SHIFT          5
#define     DRM_BLD_DSEL_VS_TOP_SEL_MASK           0x00000020
#define         DRM_BLD_DSEL_VS_TOP_SEL_V1         (1UL<<DRM_BLD_DSEL_VS_TOP_SEL_SHIFT)
#define         DRM_BLD_DSEL_VS_TOP_SEL_V0         (0UL<<DRM_BLD_DSEL_VS_TOP_SEL_SHIFT)
#define     DRM_BLD_DSEL_VS_BLD_TOP_SHIFT          6
#define     DRM_BLD_DSEL_VS_BLD_TOP_MASK           0x00000040
#define         DRM_BLD_DSEL_VS_BLD_TOP            (1UL<<DRM_BLD_DSEL_VS_BLD_TOP_SHIFT)
#define         DRM_BLD_DSEL_VS_BLD_BOTTOM         (0UL<<DRM_BLD_DSEL_VS_BLD_TOP_SHIFT)
#define     DRM_BLD_DSEL_VS_BLD_BOTH_SHIFT         7
#define     DRM_BLD_DSEL_VS_BLD_BOTH_MASK          0x00000080
#define         DRM_BLD_DSEL_VS_BLD_BOTH           (1UL<<DRM_BLD_DSEL_VS_BLD_BOTH_SHIFT)
#define         DRM_BLD_DSEL_VS_BLD_TOP_OR_BOTTOM  (0UL<<DRM_BLD_DSEL_VS_BLD_BOTH_SHIFT)
#define     DRM_BLD_DSEL_BLD1_DMUX0_SHIFT          8
#define     DRM_BLD_DSEL_BLD1_DMUX0_MASK           0x00000300
#define         DRM_BLD_DSEL_BLD1_DMUX0_VC         (DRM_PLANE_VC<<DRM_BLD_DSEL_BLD1_DMUX0_SHIFT)
#define         DRM_BLD_DSEL_BLD1_DMUX0_V1         (DRM_PLANE_V1<<DRM_BLD_DSEL_BLD1_DMUX0_SHIFT)
#define         DRM_BLD_DSEL_BLD1_DMUX0_OSD        (DRM_PLANE_OSD<<DRM_BLD_DSEL_BLD1_DMUX0_SHIFT)
#define         DRM_BLD_DSEL_BLD1_DMUX0_GPP        (DRM_PLANE_GPP<<DRM_BLD_DSEL_BLD1_DMUX0_SHIFT)
#define     DRM_BLD_DSEL_BLD1_DMUX1_SHIFT          12
#define     DRM_BLD_DSEL_BLD1_DMUX1_MASK           0x00003000
#define         DRM_BLD_DSEL_BLD1_DMUX1_VC         (DRM_PLANE_VC<<DRM_BLD_DSEL_BLD1_DMUX1_SHIFT)
#define         DRM_BLD_DSEL_BLD1_DMUX1_V1         (DRM_PLANE_V1<<DRM_BLD_DSEL_BLD1_DMUX1_SHIFT)
#define         DRM_BLD_DSEL_BLD1_DMUX1_OSD        (DRM_PLANE_OSD<<DRM_BLD_DSEL_BLD1_DMUX1_SHIFT)
#define         DRM_BLD_DSEL_BLD1_DMUX1_GPP        (DRM_PLANE_GPP<<DRM_BLD_DSEL_BLD1_DMUX1_SHIFT)
#define     DRM_BLD_DSEL_BLD2_DMUX1_SHIFT          20
#define     DRM_BLD_DSEL_BLD2_DMUX1_MASK           0x00700000
#define         DRM_BLD_DSEL_BLD2_DMUX1_VC         (DRM_PLANE_VC<<DRM_BLD_DSEL_BLD2_DMUX1_SHIFT)
#define         DRM_BLD_DSEL_BLD2_DMUX1_V1         (DRM_PLANE_V1<<DRM_BLD_DSEL_BLD2_DMUX1_SHIFT)
#define         DRM_BLD_DSEL_BLD2_DMUX1_OSD        (DRM_PLANE_OSD<<DRM_BLD_DSEL_BLD2_DMUX1_SHIFT)
#define         DRM_BLD_DSEL_BLD2_DMUX1_GPP        (DRM_PLANE_GPP<<DRM_BLD_DSEL_BLD2_DMUX1_SHIFT)
#define         DRM_BLD_DSEL_BLD2_DMUX1_BLD1       (DRM_PLANE_BLD<<DRM_BLD_DSEL_BLD2_DMUX1_SHIFT)
#define     DRM_BLD_DSEL_BLD23_DMUX01_SHIFT        24
#define     DRM_BLD_DSEL_BLD23_DMUX01_MASK         0x07000000
#define         DRM_BLD_DSEL_BLD23_DMUX01_VC       (DRM_PLANE_VC<<DRM_BLD_DSEL_BLD23_DMUX01_SHIFT)
#define         DRM_BLD_DSEL_BLD23_DMUX01_V1       (DRM_PLANE_V1<<DRM_BLD_DSEL_BLD23_DMUX01_SHIFT)
#define         DRM_BLD_DSEL_BLD23_DMUX01_OSD      (DRM_PLANE_OSD<<DRM_BLD_DSEL_BLD23_DMUX01_SHIFT)
#define         DRM_BLD_DSEL_BLD23_DMUX01_GPP      (DRM_PLANE_GPP<<DRM_BLD_DSEL_BLD23_DMUX01_SHIFT)
#define         DRM_BLD_DSEL_BLD23_DMUX01_BLD2     (DRM_PLANE_BLD<<DRM_BLD_DSEL_BLD23_DMUX01_SHIFT)
/* AUX_GPP_ALPHA is in Rev C and beyond */
#define     DRM_BLD_DSEL_AUX_GPP_ALPHA_SHIFT       31
#define     DRM_BLD_DSEL_AUX_GPP_ALPHA_MASK        0x80000000
#define         DRM_BLD_DSEL_AUX_GPP_ALPHA_GPP     (1UL<<DRM_BLD_DSEL_AUX_GPP_ALPHA_SHIFT)
#define         DRM_BLD_DSEL_AUX_GPP_ALPHA_VS1     (0UL<<DRM_BLD_DSEL_AUX_GPP_ALPHA_SHIFT)


#define DRM_CRS_POS_REG(x)                         (DRM_BASE(x) + 0x60)
#define DRM_CRS_POS_INDEX                          24
#define     DRM_CRS_POS_X_SHIFT                    0
#define     DRM_CRS_POS_X_MASK                     0x0000ffff
#define     DRM_CRS_POS_Y_SHIFT                    16
#define     DRM_CRS_POS_Y_MASK                     0x0fff0000

#define DRM_CRS_SIZE_REG(x)                        (DRM_BASE(x) + 0x64)
#define DRM_CRS_SIZE_INDEX                         25
#define     DRM_CRS_SIZE_X_SHIFT                   0
#define     DRM_CRS_SIZE_X_MASK                    0x00000fff
#define     DRM_CRS_SIZE_Y_SHIFT                   16
#define     DRM_CRS_SIZE_Y_MASK                    0x0fff0000

#define DRM_CRS_MISC_REG(x)                        (DRM_BASE(x) + 0x68)
#define DRM_CRS_MISC_INDEX                         26
#define     DRM_CRS_MISC_STRIDE_SHIFT              0
#define     DRM_CRS_MISC_STRIDE_MASK               0x00000fff
#define     DRM_CRS_MISC_INVERT_SEL_SHIFT          12
#define     DRM_CRS_MISC_INVERT_SEL_MASK           0x0003000

#define     DRM_CRS_MISC_AF_ENABLE_SHIFT           24
#define     DRM_CRS_MISC_AF_ENABLE_MASK            0x01000000
#define     DRM_CRS_MISC_MBUF_RST_SHIFT            25
#define     DRM_CRS_MISC_MBUF_RST_MASK             0x02000000
#define     DRM_CRS_MISC_DF_WAIT_SHIFT             26
#define     DRM_CRS_MISC_DF_WAIT_MASK              0xfc000000

#define DRM_CRS_ADDR_REG(x)                        (DRM_BASE(x) + 0x6C)
#define DRM_CRS_ADDR_INDEX                         27
#define     DRM_CRS_ADDR_SHIFT                     0
#define     DRM_CRS_ADDR_MASK                      0x1fffffff

/* crs palette 1, 2, 3 (i = 0 ~ 2) */
#define DRM_CRS_PLT_REG(x, i)                      (DRM_BASE(x) + 0x70 + i*0x04)
#define DRM_CRS_PLT_INDEX(i)                       28 + i
#define     DRM_CRS_PLT_Y_SHIFT                    0
#define     DRM_CRS_PLT_Y_MASK                     0x000000ff
#define     DRM_CRS_PLT_CB_SHIFT                   8
#define     DRM_CRS_PLT_CB_MASK                    0x0000ff00
#define     DRM_CRS_PLT_CR_SHIFT                   16
#define     DRM_CRS_PLT_CR_MASK                    0x00ff0000

#define DRM_OSD_PTR_REG(x)                         (DRM_BASE(x) + 0x80)
#define DRM_OSD_PTR_INDEX                          32
#define     DRM_OSD_PTR_ADDR_SHIFT                 0
#define     DRM_OSD_PTR_ADDR_MASK                  0x1fffffff


#define DRM_OSD_MFSZ_REG(x)                        (DRM_BASE(x) + 0x84)
#define DRM_OSD_MFSZ_INDEX                         33
#if ISTRINITYREVA
#define     DRM_OSD_MFSZ_PLT_DWORD_SHIFT           0
#define     DRM_OSD_MFSZ_PLT_DWORD_MASK            0x000000ff
#define     DRM_OSD_MFSZ_FF1_DWORD_SHIFT           16
#define     DRM_OSD_MFSZ_FF1_DWORD_MASK            0x00ff0000
#define     DRM_OSD_MFSZ_FF2_DWORD_SHIFT           24
#define     DRM_OSD_MFSZ_FF2_DWORD_MASK            0xff000000
#else
#define     DRM_OSD_MAX_REQ_FF1_SHIFT              16
#define     DRM_OSD_MAX_REQ_FF1_MASK               0x00030000
#define     DRM_OSD_MFSZ_FF1_DWORD_SHIFT           18
#define     DRM_OSD_MFSZ_FF1_DWORD_MASK            0x00fC0000
#define     DRM_OSD_MAX_REQ_FF2_SHIFT              24
#define     DRM_OSD_MAX_REQ_FF2_MASK               0x03000000
#define     DRM_OSD_MFSZ_FF2_DWORD_SHIFT           26
#define     DRM_OSD_MFSZ_FF2_DWORD_MASK            0xfC000000
#endif

#define DRM_OSD_FILTER_DEFS_REG(x)                 (DRM_BASE(x) + 0x88)
#define DRM_OSD_FILTER_DEFS_INDEX                  34
#define     DRM_OSD_FILTER_DEFS_XSCL_NORM_SHIFT    0
#define     DRM_OSD_FILTER_DEFS_XSCL_NORM_MASK     0x00000003
#if ISTRINITYREVA
#define     DRM_OSD_FILTER_DEFS_PAL_THRESH_SHIFT   4
#define     DRM_OSD_FILTER_DEFS_PAL_THRESH_MASK    0x00000030
#define     DRM_OSD_FILTER_DEFS_GFX_THRESH_SHIFT   6
#define     DRM_OSD_FILTER_DEFS_GFX_THRESH_MASK    0x000000C0
#define     DRM_OSD_FILTER_DEFS_OSD_PF_RST_SHIFT   8
#define     DRM_OSD_FILTER_DEFS_OSD_PF_RST_MASK    0x00000100
#else
#define     DRM_OSD_FILTER_DEFS_MREQ_CONCAT_SHIFT  4
#define     DRM_OSD_FILTER_DEFS_MREQ_CONCAT_MASK   0x00000010
#define     DRM_OSD_FILTER_DEFS_MREQ_HALFLINE_SHIFT  5
#define     DRM_OSD_FILTER_DEFS_MREQ_HALFLINE_MASK   0x00000020
#endif

#define DRM_VBI_POS_REG(x)                         (DRM_BASE(x) + 0x90)
#define DRM_VBI_POS_INDEX                          36
#define     DRM_VBI_POS_X_SHIFT                    0
#define     DRM_VBI_POS_X_MASK                     0x0000ffff
#define     DRM_VBI_POS_Y_SHIFT                    16
#define     DRM_VBI_POS_Y_MASK                     0x0fff0000

#define DRM_VBI_SIZE_REG(x)                        (DRM_BASE(x) + 0x94)
#define DRM_VBI_SIZE_INDEX                         37
#define     DRM_VBI_SIZE_X_SHIFT                   0
#define     DRM_VBI_SIZE_X_MASK                    0x00000fff
#define     DRM_VBI_SIZE_Y_SHIFT                   16
#define     DRM_VBI_SIZE_Y_MASK                    0x0fff0000

#define DRM_VBI_MISC_REG(x)                        (DRM_BASE(x) + 0x98)
#define DRM_VBI_MISC_INDEX                         38
#define     DRM_VBI_MISC_STRIDE_SHIFT              0
#define     DRM_VBI_MISC_STRIDE_MASK               0xffff
#if ISTRINITYREVA
#define     DRM_VBI_MISC_FETCH_SIZE_SHIFT          16
#define     DRM_VBI_MISC_FETCH_SIZE_MASK           0x00ff0000
#else
/* revB and beyond */
#define     DRM_VBI_MISC_FETCH_SIZE_SHIFT          18
#define     DRM_VBI_MISC_FETCH_SIZE_MASK           0x00fC0000
#define     DRM_VBI_MISC_MAX_REQ_SHIFT             16
#define     DRM_VBI_MISC_MAX_REQ_MASK              0x00030000
#endif

#define     DRM_VBI_MISC_AF_ENABLE_SHIFT           24
#define     DRM_VBI_MISC_AF_ENABLE_MASK            0x01000000
#define     DRM_VBI_MISC_MBUF_RST_SHIFT            25
#define     DRM_VBI_MISC_MBUF_RST_MASK             0x02000000
#define     DRM_VBI_MISC_DF_WAIT_SHIFT             26
#define     DRM_VBI_MISC_DF_WAIT_MASK              0xfc000000

#define DRM_VBI_ADDR_REG(x)                        (DRM_BASE(x) + 0x9C)
#define DRM_VBI_ADDR_INDEX                         39
#define     DRM_VBI_ADDR_SHIFT                     0
#define     DRM_VBI_ADDR_MASK                      0x1fffffff

#define DRM_GPP_POS_REG(x)                         (DRM_BASE(x) + 0xA0)
#define DRM_GPP_POS_INDEX                          40
#define     DRM_GPP_POS_X_SHIFT                    0
#define     DRM_GPP_POS_X_MASK                     0x0000ffff
#define     DRM_GPP_POS_Y_SHIFT                    16
#define     DRM_GPP_POS_Y_MASK                     0x0fff0000

#define DRM_GPP_SIZE_REG(x)                        (DRM_BASE(x) + 0xA4)
#define DRM_GPP_SIZE_INDEX                         41
#define     DRM_GPP_SIZE_X_SHIFT                   0
#define     DRM_GPP_SIZE_X_MASK                    0x00000fff
#define     DRM_GPP_SIZE_Y_SHIFT                   16
#define     DRM_GPP_SIZE_Y_MASK                    0x0fff0000

#define DRM_GPP_MISC_REG(x)                        (DRM_BASE(x) + 0xA8)
#define DRM_GPP_MISC_INDEX                         42
#define     DRM_GPP_MISC_STRIDE_SHIFT              0
#define     DRM_GPP_MISC_STRIDE_MASK               0xffff
#if ISTRINITYREVA
#define     DRM_GPP_MISC_FETCH_SIZE_SHIFT          16
#define     DRM_GPP_MISC_FETCH_SIZE_MASK           0x00ff0000
#else
/* revB and beyond */
#define     DRM_GPP_MISC_FETCH_SIZE_SHIFT          18
#define     DRM_GPP_MISC_FETCH_SIZE_MASK           0x00fC0000
#define     DRM_GPP_MISC_MAX_REQ_SHIFT             16
#define     DRM_GPP_MISC_MAX_REQ_MASK              0x00030000
#endif
#define     DRM_GPP_MISC_AF_ENABLE_SHIFT           24
#define     DRM_GPP_MISC_AF_ENABLE_MASK            0x01000000
#define     DRM_GPP_MISC_MBUF_RST_SHIFT            25
#define     DRM_GPP_MISC_MBUF_RST_MASK             0x02000000
#define     DRM_GPP_MISC_DF_WAIT_SHIFT             26
#define     DRM_GPP_MISC_DF_WAIT_MASK              0xfc000000

#define DRM_GPP_ADDR_REG(x)                        (DRM_BASE(x) + 0xAC)
#define DRM_GPP_ADDR_INDEX                         43
#define     DRM_GPP_ADDR_SHIFT                     0
#define     DRM_GPP_ADDR_MASK                      0x1fffffff

#define DRM_GPP_DATA_REG(x)                        (DRM_BASE(x) + 0xB0)
#define DRM_GPP_DATA_INDEX                         44
#define     DRM_GPP_DATA_BPP16_SHIFT               0
#define     DRM_GPP_DATA_BPP16_MASK                0x00000001
#define         DRM_GPP_DATA_BPP16                 1
#define         DRM_GPP_DATA_BPP32                 0
#define     DRM_GPP_DATA_BPP16_MODE_SHIFT          1
#define     DRM_GPP_DATA_BPP16_MODE_MASK           0x00000006
#define         DRM_GPP_DATA_BPP16_MODE_4444       (3UL<<DRM_GPP_DATA_BPP16_MODE_SHIFT)
#define         DRM_GPP_DATA_BPP16_MODE_2446       (2UL<<DRM_GPP_DATA_BPP16_MODE_SHIFT)
#define         DRM_GPP_DATA_BPP16_MODE_1555       (1UL<<DRM_GPP_DATA_BPP16_MODE_SHIFT)
#define         DRM_GPP_DATA_BPP16_MODE_0556       (0UL<<DRM_GPP_DATA_BPP16_MODE_SHIFT)
#define     DRM_GPP_DATA_ALPHA_RGN_SEL_SHIFT       3
#define     DRM_GPP_DATA_ALPHA_RGN_SEL_MASK        0x00000008
#define         DRM_GPP_DATA_ALPHA_RGN_SEL_OVERWRITE (1UL<<DRM_GPP_DATA_ALPHA_RGN_SEL_SHIFT)
#define         DRM_GPP_DATA_ALPHA_RGN_SEL_PERPIXEL  (0UL<<DRM_GPP_DATA_ALPHA_RGN_SEL_SHIFT)
#define     DRM_GPP_DATA_ALPHA_RGN_SHIFT           4
#define     DRM_GPP_DATA_ALPHA_RGN_MASK            0x00000ff0

#define DRM_VDEC_INTERRUPT_EN_REG(x)               (DRM_BASE(x) + 0xF0)
#define DRM_VDEC_INTERRUPT_EN_INDEX                60
#define     DRM_VDEC_INTERRUPT_EN_LINE_SHIFT       16
#define     DRM_VDEC_INTERRUPT_EN_LINE_MASK        0x00010000
#define         DRM_VDEC_INTERRUPT_EN_LINE_ENABLE   (1UL<<DRM_VDEC_INTERRUPT_EN_LINE_SHIFT)
#define         DRM_VDEC_INTERRUPT_EN_LINE_DISABLE  (0UL<<DRM_VDEC_INTERRUPT_EN_LINE_SHIFT)
#define     DRM_VDEC_INTERRUPT_EN_VSYNC_SHIFT      20
#define     DRM_VDEC_INTERRUPT_EN_VSYNC_MASK       0x00100000
#define         DRM_VDEC_INTERRUPT_EN_VSYNC_ENABLE  (1UL<<DRM_VDEC_INTERRUPT_EN_VSYNC_SHIFT)
#define         DRM_VDEC_INTERRUPT_EN_VSYNC_DISABLE (0UL<<DRM_VDEC_INTERRUPT_EN_VSYNC_SHIFT)

#define DRM_VDEC_INTERRUPT_STATUS_REG(x)           (DRM_BASE(x) + 0xF4)
#define DRM_VDEC_INTERRUPT_STATUS_INDEX            61
#define     DRM_VDEC_INTERRUPT_STATUS_CURRENT_LINE_SHIFT 0
#define     DRM_VDEC_INTERRUPT_STATUS_CURRENT_LINE_MASK  0x00000fff
#define     DRM_VDEC_INTERRUPT_STATUS_TOP_FIELD_SHIFT    12
#define     DRM_VDEC_INTERRUPT_STATUS_TOP_FIELD_MASK     0x00001000
#define         DRM_VDEC_INTERRUPT_STATUS_TOP_FIELD_BTMODD   (1UL<<DRM_VDEC_INTERRUPT_STATUS_TOP_FIELD_SHIFT)
#define         DRM_VDEC_INTERRUPT_STATUS_TOP_FIELD_TPEVEN   (0UL<<DRM_VDEC_INTERRUPT_STATUS_TOP_FIELD_SHIFT)
#define     DRM_VDEC_INTERRUPT_STATUS_LINE_SHIFT         16
#define     DRM_VDEC_INTERRUPT_STATUS_LINE_MASK          0x00010000
#define     DRM_VDEC_INTERRUPT_STATUS_VSYNC_SHIFT        20
#define     DRM_VDEC_INTERRUPT_STATUS_VSYNC_MASK         0x00100000

#define DRM_VDEC_PROG_LINE_REG(x)                  (DRM_BASE(x) + 0xF8)
#define DRM_VDEC_PROG_LINE_INDEX                   62
#define     DRM_VDEC_PROG_LINE_LINE_SHIFT          0
#define     DRM_VDEC_PROG_LINE_LINE_MASK           0x00000fff


#define DRM_VS_CONTROL_REG(x,y)                    (DRM_BASE(x) + 0x0 | DRM_VS_BASE(y))
#define DRM_VS_CONTROL_INDEX(y)                    (DRM_VS_BASE_INDEX(y) + 0 )
#define     DRM_VS_CONTROL_VALID_COMMAND_SHIFT     0
#define     DRM_VS_CONTROL_VALID_COMMAND_MASK      0x00000001
#define     DRM_VS_CONTROL_VALID_RST_SHIFT         1
#define     DRM_VS_CONTROL_VALID_RST_MASK          0x00000002
#define     DRM_VS_CONTROL_VSPROGRESSIVE_SHIFT     2
#define     DRM_VS_CONTROL_VSPROGRESSIVE_MASK      0x00000004
#define     DRM_VS_CONTROL_DATA_FORMAT_SHIFT       4
#define     DRM_VS_CONTROL_DATA_FORMAT_MASK        0x00000030
#define         DRM_VS_CONTROL_DATA_FORMAT_420     (0UL<<DRM_VS_CONTROL_DATA_FORMAT_SHIFT)
#if ISTRINITYREVA
#define         DRM_VS_CONTROL_DATA_FORMAT_422     (1UL<<DRM_VS_CONTROL_DATA_FORMAT_SHIFT)
#define         DRM_VS_CONTROL_DATA_FORMAT_444     (3UL<<DRM_VS_CONTROL_DATA_FORMAT_SHIFT)
#endif

#define DRM_VS_STATUS_REG(x,y)                     (DRM_BASE(x) + 0x04 | DRM_VS_BASE(y))
#define DRM_VS_STATUS_INDEX(y)                     (DRM_VS_BASE_INDEX(y) + 1 )
#define     DRM_VS_STATUS_MBLK_ROW_SHIFT           0
#define     DRM_VS_STATUS_MBLK_ROW_MASK            0x000001ff
#define     DRM_VS_STATUS_ACTIVE_REGION_SHIFT      9
#define     DRM_VS_STATUS_ACTIVE_REGION_MASK       0x00000020
#define     DRM_VS_STATUS_DISPLAY_DONE_SHIFT       10
#define     DRM_VS_STATUS_DISPLAY_DONE_MASK        0x00000040
#define     DRM_VS_STATUS_TOP_FIELD_SHIFT          16
#define     DRM_VS_STATUS_TOP_FIELD_MASK           0x00010000

#define DRM_VS_POS_REG(x,y)                        (DRM_BASE(x) + 0x08 | DRM_VS_BASE(y))
#define DRM_VS_POS_INDEX(y)                        (DRM_VS_BASE_INDEX(y) + 2 )
#define     DRM_VS_POS_X_SHIFT                     0
#define     DRM_VS_POS_X_MASK                      0x0000ffff
#define     DRM_VS_POS_Y_SHIFT                     16
#define     DRM_VS_POS_Y_MASK                      0x0fff0000

#define DRM_VS_SIZE_REG(x,y)                       (DRM_BASE(x) + 0x0C | DRM_VS_BASE(y))
#define DRM_VS_SIZE_INDEX(y)                       (DRM_VS_BASE_INDEX(y) + 3 )
#define     DRM_VS_SIZE_X_SHIFT                    0
#define     DRM_VS_SIZE_X_MASK                     0x0000ffff
#define     DRM_VS_SIZE_Y_SHIFT                    16
#define     DRM_VS_SIZE_Y_MASK                     0x0fff0000

#define DRM_VS_FETCH_SIZE_REG(x,y)                 (DRM_BASE(x) + 0x10 | DRM_VS_BASE(y) )
#define DRM_VS_FETCH_SIZE_INDEX(y)                 (DRM_VS_BASE_INDEX(y) + 4 )
#define     DRM_VS_FETCH_SIZE_X_SHIFT              0
#define     DRM_VS_FETCH_SIZE_X_MASK               0x00000fff
#define     DRM_VS_FETCH_SIZE_Y_SHIFT              16
#define     DRM_VS_FETCH_SIZE_Y_MASK               0x0fff0000

#define DRM_VS_CROP_START_REG(x,y)                 (DRM_BASE(x) + 0x14 | DRM_VS_BASE(y) )
#define DRM_VS_CROP_START_INDEX(y)                 (DRM_VS_BASE_INDEX(y) + 5 )
#define     DRM_VS_CROP_START_X_SHIFT              0
#define     DRM_VS_CROP_START_X_MASK               0x00000fff
#define     DRM_VS_CROP_START_Y_SHIFT              16
#define     DRM_VS_CROP_START_Y_MASK               0x0fff0000

#define DRM_VS_CROP_ARC_CTR_REG(x,y)               (DRM_BASE(x) + 0x18 | DRM_VS_BASE(y) )
#define DRM_VS_CROP_ARC_CTR_INDEX(y)               (DRM_VS_BASE_INDEX(y) + 6 )
#define     DRM_VS_CROP_ARC_CTR_X_SHIFT            0
#define     DRM_VS_CROP_ARC_CTR_X_MASK             0x00000fff
#define     DRM_VS_CROP_ARC_CTR_X_ENABLE_MASK      0x00001000
#define     DRM_VS_CROP_ARC_CTR_X_ENABLE_SHIFT     12
#define         DRM_VS_CROP_ARC_CTR_X_ENABLE       (1UL<<DRM_VS_CROP_ARC_CTR_X_ENABLE_SHIFT)
#define         DRM_VS_CROP_ARC_CTR_X_DISABLE      (0UL<<DRM_VS_CROP_ARC_CTR_X_ENABLE_SHIFT)
#define     DRM_VS_CROP_ARC_CTR_Y_SHIFT            16
#define     DRM_VS_CROP_ARC_CTR_Y_MASK             0x0fff0000
#define     DRM_VS_CROP_ARC_CTR_Y_ENABLE_MASK      0x10000000
#define     DRM_VS_CROP_ARC_CTR_Y_ENABLE_SHIFT     28
#define         DRM_VS_CROP_ARC_CTR_Y_ENABLE       (1UL<<DRM_VS_CROP_ARC_CTR_Y_ENABLE_SHIFT)
#define         DRM_VS_CROP_ARC_CTR_Y_DISABLE      (0UL<<DRM_VS_CROP_ARC_CTR_Y_ENABLE_SHIFT)

#define DRM_VS_CROP_ARC_OFF_REG(x,y)               (DRM_BASE(x) + 0x1C | DRM_VS_BASE(y) )
#define DRM_VS_CROP_ARC_OFF_INDEX(y)               (DRM_VS_BASE_INDEX(y) + 7 )
#define     DRM_VS_CROP_ARC_OFF_X_SHIFT            0
#define     DRM_VS_CROP_ARC_OFF_X_MASK             0x00000fff
#define     DRM_VS_CROP_ARC_OFF_Y_SHIFT            16
#define     DRM_VS_CROP_ARC_OFF_Y_MASK             0x0fff0000

#define DRM_VS_WIPE_TILE_REG(x,y)                  (DRM_BASE(x) + 0x20 | DRM_VS_BASE(y) )
#define DRM_VS_WIPE_TILE_INDEX(y)                  (DRM_VS_BASE_INDEX(y) + 8 )
#define     DRM_VS_WIPE_TILE_WIPE_LINE_SHIFT       0
#define     DRM_VS_WIPE_TILE_WIPE_LINE_MASK        0x00000fff
#define     DRM_VS_WIPE_TILE_WIPE_ENABLE_SHIFT     12
#define     DRM_VS_WIPE_TILE_WIPE_ENABLE_MASK      0x00001000
#define         DRM_VS_WIPE_TILE_WIPE_ENABLE       (1UL<<DRM_VS_WIPE_TILE_WIPE_ENABLE_SHIFT)
#define         DRM_VS_WIPE_TILE_WIPE_DISABLE      (0UL<<DRM_VS_WIPE_TILE_WIPE_ENABLE_SHIFT)
#if ISTRINITYREVA
#define     DRM_VS_WIPE_TILE_WIPE_RINIT_MASK       0x00002000
#define     DRM_VS_WIPE_TILE_WIPE_RINIT_SHIFT      13
#define         DRM_VS_WIPE_TILE_WIPE_RINIT_ENABLE  (1UL<<DRM_VS_WIPE_TILE_WIPE_RINIT_SHIFT)
#define         DRM_VS_WIPE_TILE_WIPE_RINIT_DISABLE (0UL<<DRM_VS_WIPE_TILE_WIPE_RINIT_SHIFT)
#define     DRM_VS_WIPE_TILE_TILE_SIZE_Y_SHIFT     16
#define     DRM_VS_WIPE_TILE_TILE_SIZE_Y_MASK      0x0fff0000
#else
/* revB and beyond */
#define     DRM_VS_WIPE_TILE_WIPE_RINIT_LUMA_MASK  0x00002000
#define     DRM_VS_WIPE_TILE_WIPE_RINIT_LUMA_SHIFT 13
#define     DRM_VS_WIPE_TILE_WIPE_RINIT_CHROMA_MASK  0x00004000
#define     DRM_VS_WIPE_TILE_WIPE_RINIT_CHROMA_SHIFT 14
#endif
#define     DRM_VS_WIPE_TILE_TILE_ENABLE_SHIFT     28
#define     DRM_VS_WIPE_TILE_TILE_ENABLE_MASK      0x10000000
#define         DRM_VS_WIPE_TILE_TILE_ENABLE       (1UL<<DRM_VS_WIPE_TILE_TILE_ENABLE_SHIFT)
#define         DRM_VS_WIPE_TILE_TILE_DISABLE      (0UL<<DRM_VS_WIPE_TILE_TILE_ENABLE_SHIFT)

#define DRM_VS_INC_REG(x,y)                        (DRM_BASE(x) + 0x24 | DRM_VS_BASE(y) )
#define DRM_VS_INC_INDEX(y)                        (DRM_VS_BASE_INDEX(y) + 9 )
#define     DRM_VS_INC_X_SHIFT                     0
#define     DRM_VS_INC_X_MASK                      0x0000ffff
#define     DRM_VS_INC_Y_SHIFT                     16
#define     DRM_VS_INC_Y_MASK                      0xffff0000

#define DRM_VS_DDA_OFF_REG(x,y)                    (DRM_BASE(x) + 0x28 | DRM_VS_BASE(y) )
#define DRM_VS_DDA_OFF_INDEX(y)                    (DRM_VS_BASE_INDEX(y) + 10 )
#define     DRM_VS_DDA_OFF_YSCL_LM_TOP_SHIFT       0
#define     DRM_VS_DDA_OFF_YSCL_LM_TOP_MASK        0x000000ff
#define     DRM_VS_DDA_OFF_YSCL_LM_BOT_SHIFT       8
#define     DRM_VS_DDA_OFF_YSCL_LM_BOT_MASK        0x0000ff00
#define     DRM_VS_DDA_OFF_YSCL_CH_TOP_SHIFT       16
#define     DRM_VS_DDA_OFF_YSCL_CH_TOP_MASK        0x00ff0000
#define     DRM_VS_DDA_OFF_YSCL_CH_BOT_SHIFT       24
#define     DRM_VS_DDA_OFF_YSCL_CH_BOT_MASK        0xff000000

#define DRM_VS_MISC_FILTER_DEFS_REG(x,y)           (DRM_BASE(x) + 0x2C | DRM_VS_BASE(y) )
#define DRM_VS_MISC_FILTER_DEFS_INDEX(y)           (DRM_VS_BASE_INDEX(y) + 11 )
#define     DRM_VS_MISC_FILTER_DEFS_XSCL_NORM_LUMA_SHIFT     0
#define     DRM_VS_MISC_FILTER_DEFS_XSCL_NORM_LUMA_MASK      0x0000000f
#define     DRM_VS_MISC_FILTER_DEFS_XFLT_SEL_LUMA_SHIFT      4
#define     DRM_VS_MISC_FILTER_DEFS_XFLT_SEL_LUMA_MASK       0x00000030
#define     DRM_VS_MISC_FILTER_DEFS_XSCL_NORM_CHROMA_SHIFT   8
#define     DRM_VS_MISC_FILTER_DEFS_XSCL_NORM_CHROMA_MASK    0x00000f00
#define     DRM_VS_MISC_FILTER_DEFS_XFLT_SEL_CHROMA_SHIFT    12
#define     DRM_VS_MISC_FILTER_DEFS_XFLT_SEL_CHROMA_MASK     0x00003000
#define     DRM_VS_MISC_FILTER_DEFS_XLPF_ENABLE_CHROMA_SHIFT 14
#define     DRM_VS_MISC_FILTER_DEFS_XLPF_ENABLE_CHROMA_MASK  0x00004000
#define     DRM_VS_MISC_FILTER_DEFS_YSCL_NORM_LUMA_SHIFT     16
#define     DRM_VS_MISC_FILTER_DEFS_YSCL_NORM_LUMA_MASK      0x000f0000
#define     DRM_VS_MISC_FILTER_DEFS_YTAP_LUMA_SHIFT          20
#define     DRM_VS_MISC_FILTER_DEFS_YTAP_LUMA_MASK           0x00700000
#define     DRM_VS_MISC_FILTER_DEFS_YTAP_CHROMA_SHIFT        24
#define     DRM_VS_MISC_FILTER_DEFS_YTAP_CHROMA_MASK         0x03000000
#define     DRM_VS_MISC_FILTER_DEFS_YLPF_ENABLE_CHROMA_SHIFT 26
#define     DRM_VS_MISC_FILTER_DEFS_YLPF_ENABLE_CHROMA_MASK  0x04000000
#define     DRM_VS_MISC_FILTER_DEFS_FLD_SCL_LUMA_SHIFT       28
#define     DRM_VS_MISC_FILTER_DEFS_FLD_SCL_LUMA_MASK        0x10000000
#define     DRM_VS_MISC_FILTER_DEFS_FLD_SCL_CHROMA_SHIFT     29
#define     DRM_VS_MISC_FILTER_DEFS_FLD_SCL_CHROMA_MASK      0x20000000
#define     DRM_VS_MISC_FILTER_DEFS_YDCMT2SCL_LUMA_SHIFT     30
#define     DRM_VS_MISC_FILTER_DEFS_YDCMT2SCL_LUMA_MASK      0x40000000
#define     DRM_VS_MISC_FILTER_DEFS_YDCMT2SCL_CHROMA_SHIFT   31
#define     DRM_VS_MISC_FILTER_DEFS_YDCMT2SCL_CHROMA_MASK    0x80000000

#define DRM_VS_XLPF_CFF0_LUMA_REG(x,y)             (DRM_BASE(x) + 0x30 | DRM_VS_BASE(y) )
#define DRM_VS_XLPF_CFF0_LUMA_INDEX(y)             (DRM_VS_BASE_INDEX(y) + 12 )
#define     DRM_VS_XLPF_CFF0_LUMA_SHIFT            0
#define     DRM_VS_XLPF_CFF0_LUMA_MASK             0x7fffffff
#define     DRM_VS_XLPF_CFF0_LUMA_0_14_SHIFT       0
#define     DRM_VS_XLPF_CFF0_LUMA_0_14_MASK        0x0000001f
#define     DRM_VS_XLPF_CFF0_LUMA_1_13_SHIFT       5
#define     DRM_VS_XLPF_CFF0_LUMA_1_13_MASK        0x000007e0
#define     DRM_VS_XLPF_CFF0_LUMA_2_12_SHIFT       11
#define     DRM_VS_XLPF_CFF0_LUMA_2_12_MASK        0x00001f80
#define     DRM_VS_XLPF_CFF0_LUMA_3_11_SHIFT       17
#define     DRM_VS_XLPF_CFF0_LUMA_3_11_MASK        0x00fe0000
#define     DRM_VS_XLPF_CFF0_LUMA_4_10_SHIFT       24
#define     DRM_VS_XLPF_CFF0_LUMA_4_10_MASK        0x7f000000

#define DRM_VS_XLPF_CFF1_LUMA_REG(x,y)             (DRM_BASE(x) + 0x34 | DRM_VS_BASE(y) )
#define DRM_VS_XLPF_CFF1_LUMA_INDEX(y)             (DRM_VS_BASE_INDEX(y) + 13 )
#define     DRM_VS_XLPF_CFF1_LUMA_SHIFT            0
#define     DRM_VS_XLPF_CFF1_LUMA_MASK             0xffffffff
#define     DRM_VS_XLPF_CFF1_LUMA_5_9_SHIFT        0
#define     DRM_VS_XLPF_CFF1_LUMA_5_9_MASK         0x000000ff
#define     DRM_VS_XLPF_CFF1_LUMA_6_8_SHIFT        8
#define     DRM_VS_XLPF_CFF1_LUMA_6_8_MASK         0x0001ff00
#define     DRM_VS_XLPF_CFF1_LUMA_7_SHIFT          17
#define     DRM_VS_XLPF_CFF1_LUMA_7_MASK           0x07fe0000
#define     DRM_VS_XLPF_CFF1_LUMA_NORM_SHIFT       28
#define     DRM_VS_XLPF_CFF1_LUMA_NORM_MASK        0xf0000000

#define DRM_VS_CNV_LUMA_REG(x,y)                   (DRM_BASE(x) + 0x38 | DRM_VS_BASE(y) )
#define DRM_VS_CNV_LUMA_INDEX(y)                   (DRM_VS_BASE_INDEX(y) + 14 )
#define     DRM_VS_CNV_LUMA_MASK                   0x07ffffff
#define     DRM_VS_CNV_LUMA_SHIFT                  0
#define      DRM_VS_CNV_LUMA_CB2LM_SHIFT           0
#define      DRM_VS_CNV_LUMA_CB2LM_MASK            0x000000ff
#define      DRM_VS_CNV_LUMA_CR2LM_SHIFT           8
#define      DRM_VS_CNV_LUMA_CR2LM_MASK            0x0000ff00
#define      DRM_VS_CNV_LUMA_LM2LM_SHIFT           16
#define      DRM_VS_CNV_LUMA_LM2LM_MASK            0x01ff0000
#define      DRM_VS_CNV_LUMA_YOFF_SHIFT            25
#define      DRM_VS_CNV_LUMA_YOFF_MASK             0x02000000
#define      DRM_VS_CNV_LUMA_CHOFF_SHIFT           26
#define      DRM_VS_CNV_LUMA_CHOFF_MASK            0x04000000
#define     DRM_VS_CNV_LUMA_HQLTY_ONLY_SHIFT       31
#define     DRM_VS_CNV_LUMA_HQLTY_ONLY_MASK        0x80000000
#define      DRM_VS_CNV_LUMA_HQLTY_ONLY_ALL        (1UL<<DRM_VS_CNV_LUMA_HQLTY_ONLY_SHIFT)
#define      DRM_VS_CNV_LUMA_HQLTY_ONLY_HDMI       (0UL<<DRM_VS_CNV_LUMA_HQLTY_ONLY_SHIFT)

#define DRM_VS_CNV_CHROMA_REG(x,y)                 (DRM_BASE(x) + 0x3C | DRM_VS_BASE(y) )
#define DRM_VS_CNV_CHROMA_INDEX(y)                 (DRM_VS_BASE_INDEX(y) + 15 )
#define     DRM_VS_CNV_CHROMA_SHIFT                0
#define     DRM_VS_CNV_CHROMA_MASK                 0x7fffffff
#define     DRM_VS_CNV_CHROMA_CB2CB_SHIFT          0
#define     DRM_VS_CNV_CHROMA_CB2CB_MASK           0x000001ff
#define     DRM_VS_CNV_CHROMA_CR2CB_SHIFT          9
#define     DRM_VS_CNV_CHROMA_CR2CB_MASK           0x0000fe00
#define     DRM_VS_CNV_CHROMA_CB2LM_SHIFT          16
#define     DRM_VS_CNV_CHROMA_CB2LM_MASK           0x01ff0000
#define     DRM_VS_CNV_CHROMA_CR2LM_SHIFT          25
#define     DRM_VS_CNV_CHROMA_CR2LM_MASK           0x7e000000

#if ISTRINITYREVA
#define DRM_VS_MEM_CTRL_REG(x,y)                   (DRM_BASE(x) + 0x4C | DRM_VS_BASE(y) )
#define DRM_VS_MEM_CTRL_INDEX(y)                   (DRM_VS_BASE_INDEX(y) + 19 )
#define     DRM_VS_MEM_CTRL_AF_ENABLE_SHIFT        24
#define     DRM_VS_MEM_CTRL_AF_ENABLE_MASK         0x01000000
#define     DRM_VS_MEM_CTRL_MBUF_RST_SHIFT         25
#define     DRM_VS_MEM_CTRL_MBUF_RST_MASK          0x02000000
#define     DRM_VS_MEM_CTRL_DF_WAIT_SHIFT          0
#define     DRM_VS_MEM_CTRL_DF_WAIT_MASK           0x000000ff
#else
#define DRM_VS_COEFF_MEM_ADDRESS_REG(x,y)          (DRM_BASE(x) + 0x48 | DRM_VS_BASE(y) )
#define DRM_VS_COEFF_MEM_ADDRESS_MASK              0x1FFFFFFF

#define DRM_VS_COEFF_MEM_CTRL_REG(x, y)            (DRM_BASE(x) + 0x4C | DRM_VS_BASE(y) )
#define     DRM_VS_COEFF_MEM_CTRL_LOAD_EN_MASK     0x00010000
#define     DRM_VS_COEFF_MEM_CTRL_LOAD_EN_SHIFT    16
#define     DRM_VS_COEFF_MEM_CTRL_MBUF_APF_MASK    0x01000000
#define     DRM_VS_COEFF_MEM_CTRL_MBUF_APF_SHIFT   24
#define     DRM_VS_COEFF_MEM_CTRL_MBUF_RST_MASK    0x02000000
#define     DRM_VS_COEFF_MEM_CTRL_MBUF_RST_SHIFT   25
#endif

#define DRM_VS_MFSZ0_REG(x,y)                      (DRM_BASE(x) + 0x50 | DRM_VS_BASE(y) )
#define DRM_VS_MFSZ0_INDEX(y)                      (DRM_VS_BASE_INDEX(y) + 20 )
#define     DRM_VS_MFSZ0_LUMA_LB0_SHIFT            0
#define     DRM_VS_MFSZ0_LUMA_LB0_MASK             0x000000ff
#define     DRM_VS_MFSZ0_LUMA_LB1_SHIFT            8
#define     DRM_VS_MFSZ0_LUMA_LB1_MASK             0x0000ff00
#define     DRM_VS_MFSZ0_LUMA_LB2_SHIFT            16
#define     DRM_VS_MFSZ0_LUMA_LB2_MASK             0x00ff0000
#define     DRM_VS_MFSZ0_LUMA_FF1_SHIFT            24
#define     DRM_VS_MFSZ0_LUMA_FF1_MASK             0xff000000

#define DRM_VS_MFSZ1_REG(x,y)                      (DRM_BASE(x) + 0x54 | DRM_VS_BASE(y) )
#define DRM_VS_MFSZ1_INDEX(y)                      (DRM_VS_BASE_INDEX(y) + 21 )
#define     DRM_VS_MFSZ1_LUMA_FF2_SHIFT            0
#define     DRM_VS_MFSZ1_LUMA_FF2_MASK             0x000000ff
#define     DRM_VS_MFSZ1_CHROMA_LB0_SHIFT          8
#define     DRM_VS_MFSZ1_CHROMA_LB0_MASK           0x0000ff00
#define     DRM_VS_MFSZ1_CHROMA_LB1_SHIFT          16
#define     DRM_VS_MFSZ1_CHROMA_LB1_MASK           0x00ff0000
#define     DRM_VS_MFSZ1_CHROMA_FF1_SHIFT          24
#define     DRM_VS_MFSZ1_CHROMA_FF1_MASK           0xff000000

#define DRM_VS_MEM_STRIDE_REG(x,y)                 (DRM_BASE(x) + 0x58 | DRM_VS_BASE(y) )
#define DRM_VS_MEM_STRIDE_INDEX(y)                 (DRM_VS_BASE_INDEX(y) + 22 )
#define     DRM_VS_MEM_STRIDE_SHIFT                0
#define     DRM_VS_MEM_STRIDE_MASK                 0x0000ffff

#define DRM_VS_MEM_STRIDE_FACTOR_REG(x,y)          (DRM_BASE(x) + 0x5C | DRM_VS_BASE(y) )
#define DRM_VS_MEM_STRIDE_FACTOR_INDEX(y)          (DRM_VS_BASE_INDEX(y) + 23 )
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA0_SHIFT         0
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA0_MASK          0x00000003
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA1_SHIFT         4
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA1_MASK          0x00000030
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA0_SHIFT       8
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA0_MASK        0x00000300
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA1_SHIFT       12
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA1_MASK        0x00003000
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA2_SHIFT         16
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA2_MASK          0x00030000
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA3_SHIFT         20
#define     DRM_VS_MEM_STRIDE_FACTOR_LUMA3_MASK          0x00300000
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA2_SHIFT       24
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA2_MASK        0x03000000
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA3_SHIFT       28
#define     DRM_VS_MEM_STRIDE_FACTOR_CHROMA3_MASK        0x30000000

#define DRM_VS_LUMA_ADDR_0_REG(x,y)                (DRM_BASE(x) + 0x60 | DRM_VS_BASE(y) )
#define DRM_VS_LUMA_ADDR_0_INDEX(y)                (DRM_VS_BASE_INDEX(y) + 24 )
#define     DRM_VS_LUMA_ADDR_0_ADDR_SHIFT          0
#define     DRM_VS_LUMA_ADDR_0_ADDR_MASK           0x1fffffff

#define DRM_VS_LUMA_ADDR_1_REG(x,y)                (DRM_BASE(x) + 0x64 | DRM_VS_BASE(y) )
#define DRM_VS_LUMA_ADDR_1_INDEX(y)                (DRM_VS_BASE_INDEX(y) + 25 )
#define     DRM_VS_LUMA_ADDR_1_ADDR_SHIFT          0
#define     DRM_VS_LUMA_ADDR_1_ADDR_MASK           0x1fffffff

#define DRM_VS_CHROMA_ADDR_0_REG(x,y)              (DRM_BASE(x) + 0x68 | DRM_VS_BASE(y) )
#define DRM_VS_CHROMA_ADDR_0_INDEX(y)              (DRM_VS_BASE_INDEX(y) + 26 )
#define     DRM_VS_CHROMA_ADDR_0_ADDR_SHIFT        0
#define     DRM_VS_CHROMA_ADDR_0_ADDR_MASK         0x1fffffff

#define DRM_VS_CHROMA_ADDR_1_REG(x,y)              (DRM_BASE(x) + 0x6C | DRM_VS_BASE(y) )
#define DRM_VS_CHROMA_ADDR_1_INDEX(y)              (DRM_VS_BASE_INDEX(y) + 27 )
#define     DRM_VS_CHROMA_ADDR_1_ADDR_SHIFT        0
#define     DRM_VS_CHROMA_ADDR_1_ADDR_MASK         0x1fffffff

#define DRM_VS_LUMA_ADDR_2_REG(x,y)                (DRM_BASE(x) + 0x70 | DRM_VS_BASE(y) )
#define DRM_VS_LUMA_ADDR_2_INDEX(y)                (DRM_VS_BASE_INDEX(y) + 28 )
#define     DRM_VS_LUMA_ADDR_2_ADDR_SHIFT          0
#define     DRM_VS_LUMA_ADDR_2_ADDR_MASK           0x1fffffff

#define DRM_VS_LUMA_ADDR_3_REG(x,y)                (DRM_BASE(x) + 0x74 | DRM_VS_BASE(y) )
#define DRM_VS_LUMA_ADDR_3_INDEX(y)                (DRM_VS_BASE_INDEX(y) + 29 )
#define     DRM_VS_LUMA_ADDR_3_ADDR_SHIFT          0
#define     DRM_VS_LUMA_ADDR_3_ADDR_MASK           0x1fffffff

#define DRM_VS_CHROMA_ADDR_2_REG(x,y)              (DRM_BASE(x) + 0x78 | DRM_VS_BASE(y) )
#define DRM_VS_CHROMA_ADDR_2_INDEX(y)              (DRM_VS_BASE_INDEX(y) + 30 )
#define     DRM_VS_CHROMA_ADDR_2_ADDR_SHIFT        0
#define     DRM_VS_CHROMA_ADDR_2_ADDR_MASK         0x1fffffff

#define DRM_VS_CHROMA_ADDR_3_REG(x,y)              (DRM_BASE(x) + 0x7C | DRM_VS_BASE(y) )
#define DRM_VS_CHROMA_ADDR_3_INDEX(y)              (DRM_VS_BASE_INDEX(y) + 31 )
#define     DRM_VS_CHROMA_ADDR_3_ADDR_SHIFT        0
#define     DRM_VS_CHROMA_ADDR_3_ADDR_MASK         0x1fffffff

/* DRM Filter Coefficients registers */
#define DRM_OSD_XSCL_PHASE_MAX                     64
#define DRM_OSD_XSCL_CFF012_REG(x,z)               (DRM_BASE(x) + 0x1000 + (z*0x8)) 
#define DRM_OSD_XSCL_CFF012_INDEX(z)               (1024 + (z*0x2))

#define DRM_OSD_XSCL_CFF345_REG(x,z)               (DRM_BASE(x) + 0x1004 + (z*0x8))
#define DRM_OSD_XSCL_CFF345_INDEX(z)               (1025 + (z*0x2))
#define     DRM_OSD_XSCL_CFF345_5_SHIFT            0
#define     DRM_OSD_XSCL_CFF345_5_MASK             0x0000000f
#define     DRM_OSD_XSCL_CFF345_4_SHIFT            4
#define     DRM_OSD_XSCL_CFF345_4_MASK             0x000007f0
#define     DRM_OSD_XSCL_CFF345_3_SHIFT            12
#define     DRM_OSD_XSCL_CFF345_3_MASK             0x003ff000

#define DRM_VS_XSCL_CFF01_LUMA_REG(x,y,z)          (DRM_BASE(x) + DRM_SCL_BASE(y) + 0x0 + ((z)*0x10))
#define DRM_VS_XSCL_CFF01_LUMA_INDEX(y,z)          (DRM_SCL_BASE_INDEX(y) + 0 + ((z)*0x4))

#define DRM_VS_XSCL_CFF23_LUMA_REG(x,y,z)          (DRM_BASE(x) + DRM_SCL_BASE(y) + 0x4 + ((z)*0x10))
#define DRM_VS_XSCL_CFF23_LUMA_INDEX(y,z)          (DRM_SCL_BASE_INDEX(y) + 1 + ((z)*0x4))

#define DRM_VS_XSCL_CFF67_LUMA_REG(x,y,z)          (DRM_BASE(x) + DRM_SCL_BASE(y) + 0x8 + ((z)*0x10))
#define DRM_VS_XSCL_CFF67_LUMA_INDEX(y,z)          (DRM_SCL_BASE_INDEX(y) + 2 + ((z)*0x4))

#define DRM_VS_XSCL_CFF45_LUMA_REG(x,y,z)          (DRM_BASE(x) + DRM_SCL_BASE(y) + 0xC + ((z)*0x10))
#define DRM_VS_XSCL_CFF45_LUMA_INDEX(y,z)          (DRM_SCL_BASE_INDEX(y) + 3 + ((z)*0x4))


#define DRM_VS_XSCL_CFF012_CHROMA_REG(x,y,z)       (DRM_BASE(x) + DRM_SCL_BASE(y) + 0x800 + ((z)*0x8))
#define DRM_VS_XSCL_CFF012_CHROMA_INDEX(y,z)       (DRM_SCL_BASE_INDEX(y) + 512 + ((z)*0x2))

#define DRM_VS_XSCL_CFF345_CHROMA_REG(x,y,z)       (DRM_BASE(x) + DRM_SCL_BASE(y) + 0x804 + ((z)*0x8))
#define DRM_VS_XSCL_CFF345_CHROMA_INDEX(y,z)       (DRM_SCL_BASE_INDEX(y) + 513 + ((z)*0x2))

#define DRM_VS_YSCL_CFF_LUMA_REG(x,y,z)            (DRM_BASE(x) + DRM_SCL_BASE(y) + 0xC00 + ((z)*0x4))
#define DRM_VS_YSCL_CFF_LUMA_INDEX(y,z)            (DRM_SCL_BASE_INDEX(y) + 768 + (z))


/************************************/
/* Prescaler in Postprocessing unit */
/************************************/
#define POSTP_BASE                                             (ASX1_BASE + 0xA0000)

#define POSTP_CFG_REG                                          (POSTP_BASE + 0x000)
#define     POSTP_CFG_COEF_OVERRIDE_MASK                       0x00000040
#define     POSTP_CFG_COEF_OVERRIDE_SHIFT                      6

#define POSTP_DNSCL_CTRL0_REG                                  (POSTP_BASE + 0x0C0)
#define     POSTP_DNSCL_CTRL0_DST_SCAN_MASK                    0x00000001
#define     POSTP_DNSCL_CTRL0_DST_SCAN_SHIFT                   0
#define        POSTP_DNSCL_CTRL0_DST_SCAN_I                    0
#define        POSTP_DNSCL_CTRL0_DST_SCAN_P                    1
#define     POSTP_DNSCL_CTRL0_SRC_SCAN_MASK                    0x00000002
#define     POSTP_DNSCL_CTRL0_SRC_SCAN_SHIFT                   1
#define        POSTP_DNSCL_CTRL0_SRC_SCAN_I                    (0UL<<1)
#define        POSTP_DNSCL_CTRL0_SRC_SCAN_P                    (1UL<<1)
#define     POSTP_DNSCL_CTRL0_FIELD_SCALING_MASK               0x00000008
#define     POSTP_DNSCL_CTRL0_FIELD_SCALING_SHIFT              3
#define        POSTP_DNSCL_CTRL0_FIELD_SCALING_FIELD           (1UL<<3)
#define        POSTP_DNSCL_CTRL0_FIELD_SCALING_FRAME           (0UL<<3)

#define POSTP_DNSCL_CTRL1_REG                                  (POSTP_BASE + 0x0C4)
#define     POSTP_DNSCL_CTRL1_DST_HEIGHT_MASK                  0x000007FF
#define     POSTP_DNSCL_CTRL1_DST_HEIGHT_SHIFT                 0
#define     POSTP_DNSCL_CTRL1_DST_WIDTH_MASK                   0x07FF0000
#define     POSTP_DNSCL_CTRL1_DST_WIDTH_SHIFT                  16

#define POSTP_DNSCL_CTRL2_REG                                  (POSTP_BASE + 0x0C8)
#define     POSTP_DNSCL_CTRL2_DN_SCL_FACTOR_V_MASK             0x000000FF
#define     POSTP_DNSCL_CTRL2_DN_SCL_FACTOR_V_SHIFT            0
#define     POSTP_DNSCL_CTRL2_DN_SCL_FACTOR_H_MASK             0x00FF0000
#define     POSTP_DNSCL_CTRL2_DN_SCL_FACTOR_H_SHIFT            16

#define POSTP_DNSCL_CTRL3_REG                                  (POSTP_BASE + 0x0CC)
#define     POSTP_DNSCL_CTRL3_PATCH_W_MASK                     0x01FFFFFF
#define     POSTP_DNSCL_CTRL3_PATCH_W_SHIFT                    0

#define POSTP_DNSCL_VCOEF0_REG                                 (POSTP_BASE + 0x0D0)
#define POSTP_DNSCL_VCOEF1_REG                                 (POSTP_BASE + 0x0D4)
#define POSTP_DNSCL_HCOEF0_REG                                 (POSTP_BASE + 0x0D8)
#define POSTP_DNSCL_HCOEF1_REG                                 (POSTP_BASE + 0x0DC)


/**************/
/* Image Port */
/**************/
#define IMP_BASE               (ASX1_BASE + 0xB0000)

#define IMP_CONTROL_REG(x)                        (IMP_BASE + (x)*0x1000 + 0x00)
#define    IMP_CTRL_RESET_MASK                                     0x00000001
#define    IMP_CTRL_RESET_SHIFT                                           0
#define       IMP_CTRL_RUN                                           (0UL<<0)
#define       IMP_CTRL_RESET                                         (1UL<<0)
#define    IMP_CTRL_ENABLE_MASK                                    0x00000002
#define    IMP_CTRL_ENABLE_SHIFT                                          1
#define       IMP_CTRL_DISABLE                                       (0UL<<1)
#define       IMP_CTRL_ENABLE                                        (1UL<<1)
#define    IMP_CTRL_CLK_POLARITY_MASK                              0x00000004
#define    IMP_CTRL_CLK_POLARITY_SHIFT                                    2
#define       IMP_CTRL_POLARITY_NORMAL                               (0UL<<2)
#define       IMP_CTRL_POLARITY_INVERTED                             (1UL<<2)
#define    IMP_CTRL_SOURCE_MASK                                    0x00000008
#define    IMP_CTRL_SOURCE_SHIFT                                          3
#define       IMP_CTRL_SOURCE_EXTERNAL                               (0UL<<3)
#define       IMP_CTRL_SOURCE_TSS                                    (1UL<<3)

#define IMP_STATUS_REG(x)                         (IMP_BASE + (x)*0x1000 + 0x04)
#define    IMP_STAT_SYNC_MASK                                      0x00000001
#define    IMP_STAT_SYNC_SHIFT                                            0
#define       IMP_STAT_NO_SYNC                                       (0UL<<0)
#define       IMP_STAT_SYNC                                          (1UL<<0)
#define    IMP_STAT_FIELD_ID_MASK                                  0x00000002
#define    IMP_STAT_FIELD_ID_SHIFT                                        1
#define       IMP_STAT_FIELD_TOP                                     (0UL<<1)
#define       IMP_STAT_FIELD_BOTTOM                                  (1UL<<1)
#define    IMP_STAT_PROGRESSIVE_MASK                               0x00000004
#define    IMP_STAT_PROGRESSIVE_SHIFT                                     2
#define       IMP_STAT_INTERLACED                                    (0UL<<2)
#define       IMP_STAT_PROGRESSIVE                                   (1UL<<2)
#define    IMP_STAT_REPEAT_FIELD_MASK                              0x00000008
#define    IMP_STAT_REPEAT_FIELD_SHIFT                                    3
#define       IMP_STAT_NOT_REPEATED                                  (0UL<<3)
#define       IMP_STAT_REPEATED                                      (1UL<<3)
#define    IMP_STAT_VID_BUFF_IDX_MASK                              0x000000F0
#define    IMP_STAT_VID_BUFF_IDX_SHIFT                                    4
#define    IMP_STAT_VBI_BUFF_IDX_MASK                              0x00000F00
#define    IMP_STAT_VBI_BUFF_IDX_SHIFT                                    8
#define    IMP_STAT_LINE_NUM_MASK                                  0x0FFF0000
#define    IMP_STAT_LINE_NUM_SHIFT                                       16

#define IMP_INTERRUPT_ENABLE_REG(x)               (IMP_BASE + (x)*0x1000 + 0x08)
#define IMP_INTERRUPT_STATUS_REG(x)               (IMP_BASE + (x)*0x1000 + 0x0C)
#define       IMP_INT_SYNC_ACQUIRED                                  (1UL<<0)
#define       IMP_INT_SYNC_LOST                                      (1UL<<1)
#define       IMP_INT_VIDEO_START                                    (1UL<<2)
#define       IMP_INT_VIDEO_END                                      (1UL<<3)
#define       IMP_INT_TEST                                           (1UL<<4)
#define       IMP_INT_INPUT_FIFO_OFLOW                               (1UL<<5)
#define       IMP_INT_CHROMA_FIFO_OFLOW                              (1UL<<6)
#define       IMP_INT_LUMA_FIFO_OFLOW                                (1UL<<7)
#define       IMP_INT_VBI_START                                      (1UL<<8)
#define       IMP_INT_VBI_END                                        (1UL<<9)

#define IMP_CONFIG_REG(x)                         (IMP_BASE + (x)*0x1000 + 0x10)
#define    IMP_CFG_VIDEO_STORE_MASK                                0x00000001
#define    IMP_CFG_VIDEO_STORE_SHIFT                                      0
#define       IMP_CFG_VIDEO_DISCARD                                  (0UL<<0)
#define       IMP_CFG_VIDEO_STORE                                    (1UL<<0)
#define    IMP_CFG_DATA_WIDTH_MASK                                 0x00000002
#define    IMP_CFG_DATA_WIDTH_SHIFT                                       1
#define       IMP_CFG_DATA_WIDTH_16                                  (0UL<<1)
#define       IMP_CFG_DATA_WIDTH_8                                   (1UL<<1)
#define    IMP_CFG_BYTE_SWAP_MASK                                  0x00000004
#define    IMP_CFG_BYTE_SWAP_SHIFT                                        2
#define       IMP_CFG_BYTE_SWAP_DISABLE                              (0UL<<2)
#define       IMP_CFG_BYTE_SWAP_ENABLE                               (1UL<<2)
#define    IMP_CFG_BUFF_FORMAT_MASK                                0x00000008
#define    IMP_CFG_BUFF_FORMAT_SHIFT                                      3
#define       IMP_CFG_BUFF_FORMAT_PROGRESSIVE                        (0UL<<3)
#define       IMP_CFG_BUFF_FORMAT_INTERLEAVED                        (1UL<<3)
#define    IMP_CFG_VIDEO_BUFF_COUNT_MASK                           0x000000F0
#define    IMP_CFG_VIDEO_BUFF_COUNT_SHIFT                                 4
#define    IMP_CFG_LUMA_PITCH_MASK                                 0x00000100
#define    IMP_CFG_LUMA_PITCH_SHIFT                                       8
#define       IMP_CFG_LUMA_PITCH_1                                   (0UL<<8)
#define       IMP_CFG_LUMA_PITCH_2                                   (1UL<<8)
#define    IMP_CFG_CHROMA_PITCH_MASK                               0x00000200
#define    IMP_CFG_CHROMA_PITCH_SHIFT                                     9
#define       IMP_CFG_CHROMA_PITCH_1                                 (0UL<<9)
#define       IMP_CFG_CHROMA_PITCH_2                                 (1UL<<9)
#define    IMP_CFG_CHROMA_DECIMATION_MASK                          0x00000400
#define    IMP_CFG_CHROMA_DECIMATION_SHIFT                               10
#define       IMP_CFG_CHROMA_DECIMATION_DISABLE                     (0UL<<10)
#define       IMP_CFG_CHROMA_DECIMATION_ENABLE                      (1UL<<10)
#define    IMP_CFG_DECIMATION_MODE_MASK                            0x00000800
#define    IMP_CFG_DECIMATION_MODE_SHIFT                                 11
#define       IMP_CFG_CHROMA_DECIMATION_FIELD                       (0UL<<11)
#define       IMP_CFG_CHROMA_DECIMATION_FRAME                       (1UL<<11)
#define    IMP_CFG_FORMAT_MASK                                     0x00001000
#define    IMP_CFG_FORMAT_SHIFT                                          12
#define       IMP_CFG_FORMAT_656                                    (0UL<<12)
#define       IMP_CFG_FORMAT_VIP2                                   (1UL<<12)
#define    IMP_CFG_FIELD_PARITY_MASK                               0x00002000
#define    IMP_CFG_FIELD_PARITY_SHIFT                                    13
#define       IMP_CFG_FIELD_PARITY_NORMAL                           (0UL<<13)
#define       IMP_CFG_FIELD_PARITY_INVERT                           (1UL<<13)
#define    IMP_CFG_ENCRYPTION_MASK                                 0x00004000
#define    IMP_CFG_ENCRYPTION_SHIFT                                      14
#define       IMP_CFG_ENCRYPTION_DISABLE                            (0UL<<14)
#define       IMP_CFG_ENCRYPTION_ENABLE                             (1UL<<14)
#define    IMP_CFG_VBI_STORE_MASK                                  0x00008000
#define    IMP_CFG_VBI_STORE_SHIFT                                       15
#define       IMP_CFG_VBI_DISCARD                                   (0UL<<15)
#define       IMP_CFG_VBI_STORE                                     (1UL<<15)
#define    IMP_CFG_VBI_BUFF_COUNT_MASK                             0x000F0000
#define    IMP_CFG_VBI_BUFF_COUNT_SHIFT                                  16
#define    IMP_CFG_VBI_TYPE_MASK                                   0x00100000
#define    IMP_CFG_VBI_TYPE_SHIFT                                        20
#define       IMP_CFG_VBI_LUMA                                      (0UL<<20)
#define       IMP_CFG_VBI_CHROMA_LUMA                               (1UL<<20)
#define    IMP_CFG_PASSTHROUGH_MASK                                0x00200000
#define    IMP_CFG_PASSTHROUGH_SHIFT                                     21
#define       IMP_CFG_INTERPRET                                     (0UL<<21)
#define       IMP_CFG_PASSTHROUGH                                   (1UL<<21)

#define IMP_VBI_LINE_RANGE_REG(x)                 (IMP_BASE + (x)*0x1000 + 0x14)
#define    IMP_VBI_START_LINE_MASK                                 0x00000FFF
#define    IMP_VBI_START_LINE_SHIFT                                       0
#define    IMP_VBI_END_LINE_MASK                                   0x0FFF0000
#define    IMP_VBI_END_LINE_SHIFT                                        16

#define IMP_VBI_BYTE_RANGE_REG(x)                 (IMP_BASE + (x)*0x1000 + 0x18)
#define    IMP_VBI_MIN_BYTE_COUNT_MASK                             0x00000FFF
#define    IMP_VBI_MIN_BYTE_COUNT_SHIFT                                   0
#define    IMP_VBI_MAX_BYTE_COUNT_MASK                             0x0FFF0000
#define    IMP_VBI_MAX_BYTE_COUNT_SHIFT                                  16

#define IMP_VBI_PITCH_REG(x)                      (IMP_BASE + (x)*0x1000 + 0x1C)
#define    IMP_VBI_PITCH_MASK                                      0x00000FFF
#define    IMP_VBI_PITCH_SHIFT                                            0

#define IMP_IMAGE_SIZE_REG(x)                     (IMP_BASE + (x)*0x1000 + 0x20)
#define    IMP_IMAGE_WIDTH_MASK                                    0x00000FFF
#define    IMP_IMAGE_WIDTH_SHIFT                                          0
#define    IMP_IMAGE_HEIGHT_MASK                                   0x0FFF0000
#define    IMP_IMAGE_HEIGHT_SHIFT                                        16

#define IMP_PITCH_REG(x)                          (IMP_BASE + (x)*0x1000 + 0x24)
#define    IMP_IMAGE_PITCH_MASK                                    0x00000FFF
#define    IMP_IMAGE_PITCH_SHIFT                                          0

#define IMP_VBI_BUFFER_REG(x)                     (IMP_BASE + (x)*0x1000 + 0x28)
#define IMP_VBI_OFFSET_REG(x)                     (IMP_BASE + (x)*0x1000 + 0x2C)
#define IMP_LUMA_BUFFER_REG(x)                    (IMP_BASE + (x)*0x1000 + 0x30)
#define IMP_CHROMA_BUFFER_REG(x)                  (IMP_BASE + (x)*0x1000 + 0x34)
#define IMP_LUMA_OFFSET_REG(x)                    (IMP_BASE + (x)*0x1000 + 0x38)
#define IMP_CHROMA_OFFSET_REG(x)                  (IMP_BASE + (x)*0x1000 + 0x3C)


/********************/
/* Internal Encoder */
/********************/
/* Last updated 2004/07/29 */

#define CNXT_TVENC_NUM_UNITS 3 
#define CNXT_TVENC_UNIT_0    0
#define CNXT_TVENC_UNIT_HD   CNXT_TVENC_UNIT_0
#define CNXT_TVENC_UNIT_1    1
#define CNXT_TVENC_UNIT_SD   CNXT_TVENC_UNIT_1
/* for revC and beyond */
#define CNXT_TVENC_UNIT_2    2
#define CNXT_TVENC_UNIT_HD_AUX  CNXT_TVENC_UNIT_2

/**********************************************************************************/
/* Encoder Registers (HD and SD dencs, and HDMI)                                  */
/*                                                                                */
/* The Encoder block contains encoders for two simultaneous video outputs,        */
/* display 0 and display 1.  The HD denc, SDL denc, and HDMI connect to           */
/* display 0, while the SDX denc connects to display 1.                           */
/* The encoder registers are in several levels:                                   */
/*  1. ENCTOP_ registers pertain to both displays.                                */
/*  2. HHSTOP_ registers pertain to display 0 (all encoders).                     */
/*  3. HDENC_  registers pertain to the HD Denc (display 0 high definition).      */
/*  4. ENC(0)_ registers pertain to the SDL Denc (display 0 standard definition). */
/*  5. ENC(1)_ registers pertain to the SDX Denc (display 1 standard definition). */
/*  6. HDMI_   registers pertain to the HDMI interface (display 0).               */
/**********************************************************************************/

/**********************/
/* TVENC BASE ADDRESS */
/**********************/
#define ENCTOP_BASE                                            (ASX1_BASE + 0xD0000)

#if ISTRINITYREVA

#define ENCTOP_DAC_STATUS_REG                                  (ENCTOP_BASE + 0x00)
#define     ENCTOP_DAC_STS_MONSTAT_A_MASK                      0x00000100
#define     ENCTOP_DAC_STS_MONSTAT_A_SHIFT                     8
#define     ENCTOP_DAC_STS_MONSTAT_B_MASK                      0x00000200
#define     ENCTOP_DAC_STS_MONSTAT_B_SHIFT                     9
#define     ENCTOP_DAC_STS_MONSTAT_C_MASK                      0x00000400
#define     ENCTOP_DAC_STS_MONSTAT_C_SHIFT                     10
#define     ENCTOP_DAC_STS_MONSTAT_D_MASK                      0x00000800
#define     ENCTOP_DAC_STS_MONSTAT_D_SHIFT                     11
#define     ENCTOP_DAC_STS_MONSTAT_E_MASK                      0x00001000
#define     ENCTOP_DAC_STS_MONSTAT_E_SHIFT                     12
#define     ENCTOP_DAC_STS_MONSTAT_F_MASK                      0x00002000
#define     ENCTOP_DAC_STS_MONSTAT_F_SHIFT                     13
#define     ENCTOP_DAC_STS_MONSTAT_G_MASK                      0x00004000
#define     ENCTOP_DAC_STS_MONSTAT_G_SHIFT                     14
#define     ENCTOP_DAC_STS_MACROVISION_DEV_MASK                0x80000000
#define     ENCTOP_DAC_STS_MACROVISION_DEV_SHIFT               31

#define ENCTOP_RESET_REG                                       (ENCTOP_BASE + 0x04)
#define     ENCTOP_RESET_REG_RESET_MASK                        0x00000001
#define     ENCTOP_RESET_REG_RESET_SHIFT                       0

#define ENCTOP_DAC_ENABLE_REG                                  (ENCTOP_BASE + 0x08)

#define     ENCTOP_DAC_ENABLE_ALL_DAC_MASK                     0x0000007F
#define     ENCTOP_DAC_ENABLE_ALL_DAC_SHIFT                    0
#define     ENCTOP_DAC_ENABLE_DAC_A_ENABLE_MASK                0x00000001
#define     ENCTOP_DAC_ENABLE_DAC_A_ENABLE_SHIFT               0
#define         ENCTOP_DAC_ENABLE_DAC_A_ENABLE                 (1<<0)
#define     ENCTOP_DAC_ENABLE_DAC_B_ENABLE_MASK                0x00000002
#define     ENCTOP_DAC_ENABLE_DAC_B_ENABLE_SHIFT               1
#define         ENCTOP_DAC_ENABLE_DAC_B_ENABLE                 (1UL<<1)
#define     ENCTOP_DAC_ENABLE_DAC_C_ENABLE_MASK                0x00000004
#define     ENCTOP_DAC_ENABLE_DAC_C_ENABLE_SHIFT               2
#define         ENCTOP_DAC_ENABLE_DAC_C_ENABLE                 (1UL<<2)
#define     ENCTOP_DAC_ENABLE_DAC_D_ENABLE_MASK                0x00000008
#define     ENCTOP_DAC_ENABLE_DAC_D_ENABLE_SHIFT               3
#define         ENCTOP_DAC_ENABLE_DAC_D_ENABLE                 (1UL<<3)
#define     ENCTOP_DAC_ENABLE_DAC_E_ENABLE_MASK                0x00000010
#define     ENCTOP_DAC_ENABLE_DAC_E_ENABLE_SHIFT               4
#define         ENCTOP_DAC_ENABLE_DAC_E_ENABLE                 (1UL<<4)
#define     ENCTOP_DAC_ENABLE_DAC_F_ENABLE_MASK                0x00000020
#define     ENCTOP_DAC_ENABLE_DAC_F_ENABLE_SHIFT               5
#define         ENCTOP_DAC_ENABLE_DAC_F_ENABLE                 (1<<5)
#define     ENCTOP_DAC_ENABLE_DAC_G_ENABLE_MASK                0x00000040
#define     ENCTOP_DAC_ENABLE_DAC_G_ENABLE_SHIFT               6
#define         ENCTOP_DAC_ENABLE_DAC_G_ENABLE                 (1<<6)
#define     ENCTOP_DAC_ENABLE_PDN_DEFG_MASK                    0x00020000
#define     ENCTOP_DAC_ENABLE_PDN_DEFG_SHIFT                   17
#define         ENCTOP_DAC_ENABLE_PDN_DEFG_ENABLE              (1UL<<17)
#define         ENCTOP_DAC_ENABLE_PDN_DEFG_DISABLE             (0UL<<17)
#define     ENCTOP_DAC_ENABLE_PDN_ABC_MASK                     0x00010000
#define     ENCTOP_DAC_ENABLE_PDN_ABC_SHIFT                    16
#define         ENCTOP_DAC_ENABLE_PDN_ABC_ENABLE               (1UL<<16)
#define         ENCTOP_DAC_ENABLE_PDN_ABC_DISABLE              (0UL<<16)
#define     ENCTOP_DAC_ENABLE_AUTO_CHECK_MASK                  0x40000000
#define     ENCTOP_DAC_ENABLE_AUTO_CHECK_SHIFT                 30
#define         ENCTOP_DAC_ENABLE_AUTO_CHECK_DISABLE           (0UL<<30)
#define         ENCTOP_DAC_ENABLE_AUTO_CHECK_ENABLE            (1UL<<30)
#define     ENCTOP_DAC_ENABLE_CHECK_STATUS_MASK                0x80000000
#define     ENCTOP_DAC_ENABLE_CHECK_STATUS_SHIFT               31
#define         ENCTOP_DAC_ENABLE_CHECK_STATUS                 (1UL<<31)
#define     ENCTOP_DAC_ENABLE_DAC_ABC_MASK                     0x00000007
#define     ENCTOP_DAC_ENABLE_DAC_DEFG_MASK                    0x00000078
#define     ENCTOP_DAC_ENABLE_DAC_ABCDEF_MASK                  0x0000003F

#define ENCTOP_OUT_MODE_REG                                    (ENCTOP_BASE + 0x0c)
#define     ENCTOP_OUT_MODE_MASK                               0x00000007
#define     ENCTOP_OUT_MODE_SHIFT                              0

#define ENCTOP_CLK_REG                                         (ENCTOP_BASE + 0x10)
#define     ENCTOP_CLK_VDAC0_CLKSEL_MASK                       0x00000001
#define     ENCTOP_CLK_VDAC0_CLKSEL_SHIFT                      0
#define     ENCTOP_CLK_ENC0_CLKSEL_MASK                        0x00000002
#define     ENCTOP_CLK_ENC0_CLKSEL_SHIFT                       1

#define HHSTOP_BASE                                            0xE05D0200

#define HHSTOP_RESET_REG                                       (HHSTOP_BASE + 0x04)
#define     HHSTOP_RESET_TIMING_RESET_MASK                     0x00000002
#define     HHSTOP_RESET_TIMING_RESET_SHIFT                    1

#define HHSTOP_RASTER_FORMAT_REG                               (HHSTOP_BASE + 0x0c)
#define     HHSTOP_RASTER_FORMAT_MASK                          0x000000ff
#define     HHSTOP_RASTER_FORMAT_SHIFT                         0
#define     ENC_RASTER_FORMAT_480I                             0x00
#define     ENC_RASTER_FORMAT_576I                             0x01
#define     ENC_RASTER_FORMAT_480P                             0x04
#define     ENC_RASTER_FORMAT_576P                             0x05
#define     ENC_RASTER_FORMAT_720P                             0x06
#define     ENC_RASTER_FORMAT_1080I                            0x0a
#define     ENC_RASTER_FORMAT_1080I59HZ                        0x8a

#define HHSTOP_HACTIVE_REG                                     (HHSTOP_BASE + 0x10)
#define     HHSTOP_HACTIVE_HACTIVE_MASK                        0x00000fff
#define     HHSTOP_HACTIVE_HACTIVE_SHIFT                       0
#define     HHSTOP_HACTIVE_HCLK_MASK                           0x0fff0000
#define     HHSTOP_HACTIVE_HCLK_SHIFT                          16

#define HHSTOP_HBLANK_REG                                      (HHSTOP_BASE + 0x14)
#define     HHSTOP_HBLANK_HBLANK_MASK                          0x000007ff
#define     HHSTOP_HBLANK_HBLANK_SHIFT                         0

#define HHSTOP_VACTIVE_REG                                     (HHSTOP_BASE + 0x18)
#define     HHSTOP_VACTIVE_VACTIVE_MASK                        0x000007ff
#define     HHSTOP_VACTIVE_VACTIVE_SHIFT                       0
#define     HHSTOP_VACTIVE_VERT_LINES_MASK                     0x07ff0000
#define     HHSTOP_VACTIVE_VERT_LINES_SHIFT                    16

#define HHSTOP_VBLANK_REG                                      (HHSTOP_BASE + 0x1c)
#define     HHSTOP_VBLANK_VBLANK_MASK                          0x000003ff
#define     HHSTOP_VBLANK_VBLANK_SHIFT                         0

#define HHSTOP_CBAR_REG                                        (HHSTOP_BASE + 0x20)
#define     HHSTOP_CBAR_EACTIVE_MASK                           0x00000001
#define     HHSTOP_CBAR_EACTIVE_SHIFT                          0
#define         HHSTOP_CBAR_EACTIVE_BLACK_BURST                (0UL<<0)
#define         HHSTOP_CBAR_EACTIVE_ENABLE_NORMAL              (1UL<<0)
#define     HHSTOP_CBAR_ECBAR_MASK                             0x00000002
#define     HHSTOP_CBAR_ECBAR_SHIFT                            1
#define         HHSTOP_CBAR_ECBAR_NORMAL                       (0UL<<1)
#define         HHSTOP_CBAR_ECBAR_ENABLE                       (1UL<<1)
#define     HHSTOP_CBAR_BLUEFIELD_MASK                         0x00000004
#define     HHSTOP_CBAR_BLUEFIELD_SHIFT                        2
#define         HHSTOP_CBAR_BLUEFIELD_NORMAL                   (0UL<<2)
#define         HHSTOP_CBAR_BLUEFIELD_ENABLE                   (1UL<<2)
#define     HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_MASK               0x00000008
#define     HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_SHIFT              3
#define         HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_NORMAL         (0UL<<3)
#define         HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_ENABLE         (1UL<<3)


#define HDENC_BASE                                             0xE05D0400

#define HDENC_STATUS_REG                                       (HDENC_BASE + 0x00)
#define     HDENC_STATUS_FIELD_OUT_MASK                        0x00000001
#define     HDENC_STATUS_FIELD_OUT_SHIFT                       0

#define HDENC_CSC_GAIN_REG                                     (HDENC_BASE + 0x10)
#define     HDENC_CSC_GAIN_GY_MASK                             0x000000ff
#define     HDENC_CSC_GAIN_GY_SHIFT                            0
#define     HDENC_CSC_GAIN_RPR_MASK                            0x0000ff00
#define     HDENC_CSC_GAIN_RPR_SHIFT                           8
#define     HDENC_CSC_GAIN_BPB_MASK                            0x00ff0000
#define     HDENC_CSC_GAIN_BPB_SHIFT                           16

#define HDENC_CSC_SEL_REG                                      (HDENC_BASE + 0x14)
#define     HDENC_CSC_SEL_MASK                                 0x0000000f
#define     HDENC_CSC_SEL_SHIFT                                0
#define         HDENC_CSC_SD_IN_SDYCRCB_OUT                    0x0
#define         HDENC_CSC_SD_IN_HDYCRCB_OUT                    0x1
#define         HDENC_CSC_SD_IN_RBG_OUT                        0x2
#define         HDENC_CSC_HD_IN_HDYCRCB_OUT                    0x9
#define         HDENC_CSC_HD_IN_RGB_OUT                        0xA  

#define HDENC_SYNC_CONTROL_REG                                 (HDENC_BASE + 0x18)
#define     HDENC_SYNC_CTL_ALL_SYNC_MASK                       0x00000007
#define     HDENC_SYNC_CTL_ALL_SYNC_SHIFT                      0
#define         HDENC_SYNC_CTL_ALL_SYNC_ENABLE                 (0<<0)
#define         HDENC_SYNC_CTL_ALL_SYNC_DISABLE                (7<<0)
#define     HDENC_SYNC_CTL_GY_SYNC_DISABLE_MASK                0x00000001
#define     HDENC_SYNC_CTL_GY_SYNC_DISABLE_SHIFT               0
#define     HDENC_SYNC_CTL_RPR_SYNC_DISABLE_MASK               0x00000002
#define     HDENC_SYNC_CTL_RPR_SYNC_DISABLE_SHIFT              1
#define     HDENC_SYNC_CTL_BPB_SYNC_DISABLE_MASK               0x00000004
#define     HDENC_SYNC_CTL_BPB_SYNC_DISABLE_SHIFT              2

#define HDENC_CGMS_WSS_ENABLE_REG                              (HDENC_BASE + 0x1c)
#define     HDENC_CGMS_WSS_WSSINC_MASK                         0x000fffff
#define     HDENC_CGMS_WSS_WSSINC_SHIFT                        0
#define     HDENC_CGMS_WSS_EN_F1_MASK                          0x40000000
#define     HDENC_CGMS_WSS_EN_F1_SHIFT                         30
#define     HDENC_CGMS_WSS_EN_F2_MASK                          0x80000000
#define     HDENC_CGMS_WSS_EN_F2_SHIFT                         31

#define HDENC_CGMS_WSS_DATA_REG                                (HDENC_BASE + 0x20)
#define     HDENC_CGMS_WSS_DATA_MASK                           0x001ffffe
#define     HDENC_CGMS_WSS_DATA_SHIFT                          1

#define ENC_BASE_0       0xE05D0300
#define ENC_BASE_1       0xE05D0100
#define ENC_BASE(x)      ((x==CNXT_TVENC_UNIT_HD)?ENC_BASE_0:ENC_BASE_1)

/* SD Encoder registers */
#define ENC_DAC_STATUS_REG(x)                                  (ENC_BASE(x) + 0x00)
#define ENC_DAC_STATUS_INDEX                                   0
#define     ENC_DAC_STATUS_FIELD_CNT_MASK                      0x0000000F
#define     ENC_DAC_STATUS_FIELD_CNT_SHIFT                     0
#define     ENC_DAC_STATUS_CC_STAT_MASK                        0x00000010
#define     ENC_DAC_STATUS_CC_STAT_SHIFT                       4
#define     ENC_DAC_STATUS_XDS_STAT_MASK                       0x00000020
#define     ENC_DAC_STATUS_XDS_STAT_SHIFT                      5
/* the bit 31 is only available for on ENC 1(SDX) */
#define     ENC_DAC_STATUS_MV_DEV_MASK                         0x80000000
#define     ENC_DAC_STATUS_MV_DEV_SHIFT                        31

/* note ENC_RESET_REG is only available on ENC 1(SDX) */
#define ENC_RESET_REG(x)                                       (ENC_BASE(x) + 0x04)
#define ENC_RESET_INDEX                                        1
#define     ENC_RESET_TIMING_RESET_MASK                        0x00000002
#define     ENC_RESET_TIMING_RESET_SHIFT                       1

#define ENC_CONTROL1_REG(x)                                    (ENC_BASE(x) + 0x0c)
#define ENC_CONTROL1_INDEX                                     3
/* note bit 0 is only available on ENC 1, bit 1 is only available on ENC 0  */
#define     ENC_CTL1_FRAME_SYNC_EN_MASK                        0x00000001
#define     ENC_CTL1_FRAME_SYNC_EN_SHIFT                       0
#define     ENC_CTL1_CRCB_LPF_DIS_MASK                         0x00000002
#define     ENC_CTL1_CRCB_LPF_DIS_SHIFT                        1

/* this register is only available on ENC 1(SDX) */
#define ENC_LINE_TIME_REG(x)                                   (ENC_BASE(x) + 0x10)
#define ENC_LINE_TIME_INDEX                                    4
#define     ENC_LINE_TIME_HACTIVE_MASK                         0x00000fff
#define     ENC_LINE_TIME_HACTIVE_SHIFT                        0
#define     ENC_LINE_TIME_HCLK_MASK                            0x0fff0000
#define     ENC_LINE_TIME_HCLK_SHIFT                           16

#define ENC_HORIZONTAL_TIMING_REG(x)                           (ENC_BASE(x) + 0x14)
#define ENC_HORIZONTAL_TIMING_INDEX                            5
#define     ENC_HORZ_TIMING_HBURST_END_MASK                    0x000000ff
#define     ENC_HORZ_TIMING_HBURST_END_SHIFT                   0
#define     ENC_HORZ_TIMING_HBURST_BEG_MASK                    0x0000ff00
#define     ENC_HORZ_TIMING_HBURST_BEG_SHIFT                   8
#define     ENC_HORZ_TIMING_AHSYNCWIDTH_MASK                   0x00ff0000
#define     ENC_HORZ_TIMING_AHSYNCWIDTH_SHIFT                  16

/* this register is only available on ENC 1(SDX) */
#define ENC_HBLANK_REG(x)                                      (ENC_BASE(x) + 0x18)
#define ENC_HBLANK_INDEX                                       6
#define     ENC_HBLANK_VACTIVE_MASK                            0x000001ff
#define     ENC_HBLANK_VACTIVE_SHIFT                           0
#define     ENC_HBLANK_HBLANK_MASK                             0x03ff0000
#define     ENC_HBLANK_HBLANK_SHIFT                            16

/* this register is only available on ENC 1(SDX) */
#define ENC_HSYNC_REG(x)                                       (ENC_BASE(x) + 0x1C)
#define ENC_HSYNC_INDEX                                        7
#define     ENC_HSYNC_VBLANK_MASK                              0xff000000
#define     ENC_HSYNC_VBLANK_SHIFT                             24

#define ENC_CONTROL0_REG(x)                                    (ENC_BASE(x)+ 0x20)
#define ENC_CONTROL0_INDEX                                     8
#define     ENC_CTL0_ALL_MASK                                  0xFF007FF8
#define     ENC_CTL0_CVBSD_INV_MASK                            0x00000008
#define     ENC_CTL0_CVBSD_INV_SHIFT                           3
#define         ENC_CTL0_CVBSD_INV_NORMAL                      (0UL<<3)
#define         ENC_CTL0_CVBSD_INV_INVERT                      (1UL<<3)
#define     ENC_CTL0_EACTIVE_MASK                              0x00000010
#define     ENC_CTL0_EACTIVE_SHIFT                             4
#define         ENC_CTL0_EACTIVE_BLACK_BURST                   (0UL<<4)
#define         ENC_CTL0_EACTIVE_ENABLE_NORMAL                 (1UL<<4)
#define     ENC_CTL0_ECLIP_MASK                                0x00000020
#define     ENC_CTL0_ECLIP_SHIFT                               5
#define         ENC_CTL0_ECLIP_NORMAL                          (0UL<<5)
#define         ENC_CTL0_ECLIP_ENABLE                          (1UL<<5)
/* ECBAR, EACTIVE and BLUEFIELD are available on ENC 1 only */
#define     ENC_CTL0_ECBAR_MASK                                0x00000040
#define     ENC_CTL0_ECBAR_SHIFT                               6
#define         ENC_CTL0_ECBAR_NORMAL                          (0UL<<6)
#define         ENC_CTL0_ECBAR_ENABLE                          (1UL<<6)
#define     ENC_CTL0_BLUEFIELD_MASK                            0x00000080
#define     ENC_CTL0_BLUEFIELD_SHIFT                           7
#define         ENC_CTL0_BLUEFIELD_NORMAL                      (0UL<<7)
#define         ENC_CTL0_BLUEFIELD_ENABLE                      (1UL<<8)
#define     ENC_CTL0_PKFIL_SEL_MASK                            0x00000300
#define     ENC_CTL0_PKFIL_SEL_SHIFT                           8
#define         ENC_CTL0_PKFIL_SEL_FILTER0                     (0UL<<8)
#define         ENC_CTL0_PKFIL_SEL_FILTER1                     (1UL<<8)
#define         ENC_CTL0_PKFIL_SEL_FILTER2                     (2UL<<8)
#define         ENC_CTL0_PKFIL_SEL_FILTER3                     (3UL<<8)
#define         ENC_CTL0_PKFIL_SEL_FILTER4                     (0UL<<8)
#define         ENC_CTL0_PKFIL_SEL_FILTER5                     (1UL<<8)
#define         ENC_CTL0_PKFIL_SEL_FILTER6                     (2UL<<8)
#define         ENC_CTL0_PKFIL_SEL_FILTER7                     (3UL<<8)
#define     ENC_CTL0_FIL_SEL_MASK                              0x00000400
#define     ENC_CTL0_FIL_SEL_SHIFT                             10
#define         ENC_CTL0_FIL_SEL_ENABLE_PEAK_FILTERS           (0UL<<10)
#define         ENC_CTL0_FIL_SEL_ENABLE_REDUCT_FILTERS         (1UL<<10)
#define     ENC_CTL0_CROSS_FIL_MASK                            0x00000800
#define     ENC_CTL0_CROSS_FIL_SHIFT                           11
#define         ENC_CTL0_CROSS_FIL_APPLY                       (0UL<<11)
#define         ENC_CTL0_CROSS_FIL_BYPASS                      (1UL<<11)
#define     ENC_CTL0_CHROMA_BW_MASK                            0x00001000
#define     ENC_CTL0_CHROMA_BW_SHIFT                           12
#define         ENC_CTL0_CHROMA_BW_NORMAL                      (0UL<<12)
#define         ENC_CTL0_CHROMA_BW_WIDE                        (1UL<<12)
#define     ENC_CTL0_CHROMA_DISABLE_MASK                       0x00002000
#define     ENC_CTL0_CHROMA_DISABLE_SHIFT                      13
#define         ENC_CTL0_CHROMA_NORMAL                         (0UL<<13)
#define         ENC_CTL0_CHROMA_DISABLE                        (1UL<<13)
#define     ENC_CTL0_SC_RESET_MASK                             0x00004000
#define     ENC_CTL0_SC_RESET_SHIFT                            14
#define         ENC_CTL0_SC_RESET_AT_BEG_COLOR_FIELD_SEQ       (0UL<<14)
#define         ENC_CTL0_SC_RESET_DISABLE                      (1UL<<14)
#define     ENC_CTL0_FIELD_ID_MASK                             0x01000000
#define     ENC_CTL0_FIELD_ID_SHIFT                            24
#define         ENC_CTL0_FIELD_ID_DISABLE                      (0UL<<24)
#define         ENC_CTL0_FIELD_ID_ENABLE                       (1UL<<24)
#define     ENC_CTL0_SC_PATTERN_MASK                           0x02000000
#define     ENC_CTL0_SC_PATTERN_SHIFT                          25
#define         ENC_CTL0_SC_PATTERN_0_0_180_0_0_180            (0UL<<25)
#define         ENC_CTL0_SC_PATTERN_0_0_0_180_180_180          (1UL<<25)
#define     ENC_CTL0_SC_PROC_MASK                              0x04000000
#define     ENC_CTL0_SC_PROC_SHIFT                             26
#define         ENC_CTL0_SC_PROC_LINES_23_310_AND_336_623      (0UL<<26)
#define         ENC_CTL0_SC_PROC_LINES_DEF_BY_VBLANK_VACTIVE   (1UL<<26)
#define     ENC_CTL0_FM_MODULATION_MASK                        0x08000000
#define     ENC_CTL0_FM_MODULATION_SHIFT                       27
#define         ENC_CTL0_FM_MODULATION_QAM                     (0UL<<27)
#define         ENC_CTL0_FM_MODULATION_FM                      (1UL<<27)
#define     ENC_CTL0_PHASE_ALTERATION_MASK                     0x10000000
#define     ENC_CTL0_PHASE_ALTERATION_SHIFT                    28
#define         ENC_CTL0_PHASE_ALTERATION_DISABLE              (0UL<<28)
#define         ENC_CTL0_PHASE_ALTERATION_ENABLE               (1UL<<28)
#define     ENC_CTL0_SETUP_MASK                                0x20000000
#define     ENC_CTL0_SETUP_SHIFT                               29
#define         ENC_CTL0_SETUP_DISABLE                         (0UL<<29)
#define         ENC_CTL0_SETUP_ENABLE                          (1UL<<29)
#define     ENC_CTL0_LINE625_MASK                              0x40000000
#define     ENC_CTL0_LINE625_SHIFT                             30
#define         ENC_CTL0_LINE625_525_FORMAT                    (0UL<<30)
#define         ENC_CTL0_LINE625_625_FORMAT                    (1UL<<30)
#define     ENC_CTL0_VSYNC_DURATION_MASK                       0x80000000
#define     ENC_CTL0_VSYNC_DURATION_SHIFT                      31
#define         ENC_CTL0_VSYNC_3_LINES                         (0UL<<31)
#define         ENC_CTL0_VSYNC_2_5_LINES                       (1UL<<31)

#define ENC_AMPLITUDE_REG(x)                                   ENC_BASE(x) + 0x24)
#define ENC_AMPLITUDE_INDEX                                    9
#define     ENC_AMPLITUDE_ALL_MASK                             0x00ffffff
#define     ENC_AMP_BURST_AMP_MASK                             0x000000ff
#define     ENC_AMP_BURST_AMP_SHIFT                            0
#define     ENC_AMP_SYNC_AMP_MASK                              0x0000ff00
#define     ENC_AMP_SYNC_AMP_SHIFT                             8
#define     ENC_AMP_SC_AMP_MASK                                0x00ff0000
#define     ENC_AMP_SC_AMP_SHIFT                               16

#define ENC_YUV_MULTIPLICATION_REG(x)                          (ENC_BASE(x) + 0x28)
#define ENC_YUV_MULTIPLICATION_INDEX                           10
#define     ENC_YUV_MULT_MCOMPU_MASK                           0x000000ff
#define     ENC_YUV_MULT_MCOMPU_SHIFT                          0
#define     ENC_YUV_MULT_MCOMPV_MASK                           0x0000ff00
#define     ENC_YUV_MULT_MCOMPV_SHIFT                          8
#define     ENC_YUV_MULT_MCOMPY_MASK                           0x00ff0000
#define     ENC_YUV_MULT_MCOMPY_SHIFT                          16

#define ENC_YCRCB_MULTIPLICATION_REG(x)                        (ENC_BASE(x) + 0x2C)
#define ENC_YCRCB_MULTIPLICATION_INDEX                         11
#define     ENC_YCRCB_MULT_MCR_MASK                            0x000000ff
#define     ENC_YCRCB_MULT_MCR_SHIFT                           0
#define     ENC_YCRCB_MULT_MCB_MASK                            0x0000ff00
#define     ENC_YCRCB_MULT_MCB_SHIFT                           8
#define     ENC_YCRCB_MULT_MY_MASK                             0x00ff0000
#define     ENC_YCRCB_MULT_MY_SHIFT                            16
#define     ENC_YCRCB_MULT_YDELAY_MASK                         0x07000000
#define     ENC_YCRCB_MULT_YDELAY_SHIFT                        24
#define     ENC_YCRCB_MULT_MOD_YDELAY_MASK                     0xf0000000
#define     ENC_YCRCB_MULT_MOD_YDELAY_SHIFT                    28

#define ENC_SECAM_DR_REG(x)                                    (ENC_BASE(x) + 0x30)
#define ENC_SECAM_DR_INDEX                                     12
#define     ENC_SECAM_DR_MASK                                  0xffffffff
#define     ENC_SECAM_DR_SHIFT                                 0

#define ENC_SECAM_DB_REG(x)                                    (ENC_BASE(x) + 0x34)
#define ENC_SECAM_DB_INDEX                                     13
#define     ENC_SECAM_DB_MASK                                  0xffffffff
#define     ENC_SECAM_DB_SHIFT                                 0

#define ENC_DR_RANGE_REG(x)                                    (ENC_BASE(x) + 0x38)
#define ENC_DR_RANGE_INDEX                                     14
#define     ENC_DR_RANGE_MIN_MASK                              0x000007ff
#define     ENC_DR_RANGE_MIN_SHIFT                             0
#define     ENC_DR_RANGE_MAX_MASK                              0x07ff0000
#define     ENC_DR_RANGE_MAX_SHIFT                             16

#define ENC_DB_RANGE_REG(x)                                    (ENC_BASE(x) + 0x3C)
#define ENC_DB_RANGE_INDEX                                     15
#define     ENC_DB_RANGE_MIN_MASK                              0x000007ff
#define     ENC_DB_RANGE_MIN_SHIFT                             0
#define     ENC_DB_RANGE_MAX_MASK                              0x07ff0000
#define     ENC_DB_RANGE_MAX_SHIFT                             16

#define ENC_HUE_BRIGHT_CTL_REG(x)                              (ENC_BASE(x) + 0x40)
#define ENC_HUE_BRIGHT_CTL_INDEX                               16
#define     ENC_HUEBRICTL_HUEADJ_MASK                          0x000000ff
#define     ENC_HUEBRICTL_HUEADJ_SHIFT                         0
#define     ENC_HUEBRICTL_PHASEOFF_MASK                        0x0000ff00
#define     ENC_HUEBRICTL_PHASEOFF_SHIFT                       8
#define     ENC_HUEBRICTL_YOFF_MASK                            0x00ff0000
#define     ENC_HUEBRICTL_YOFF_SHIFT                           16

#define ENC_CHROMA_CTL_REG(x)                                  (ENC_BASE(x) + 0x44)
#define ENC_CHROMA_CTL_INDEX                                   17
#define     ENC_CHROMA_CTL_MULT_UU_MASK                        0x000000ff
#define     ENC_CHROMA_CTL_MULT_UU_SHIFT                       0
#define     ENC_CHROMA_CTL_MULT_VU_MASK                        0x0000ff00
#define     ENC_CHROMA_CTL_MULT_VU_SHIFT                       8
#define     ENC_CHROMA_CTL_MULT_UV_MASK                        0x00ff0000
#define     ENC_CHROMA_CTL_MULT_UV_SHIFT                       16
#define     ENC_CHROMA_CTL_MULT_VV_MASK                        0xff000000
#define     ENC_CHROMA_CTL_MULT_VV_SHIFT                       24

#define ENC_CC_CTL_REG(x)                                      (ENC_BASE(x) + 0x48)
#define ENC_CC_CTL_INDEX                                       18
#define     ENC_CC_CTL_CCSTART_MASK                            0x000001ff
#define     ENC_CC_CTL_CCSTART_SHIFT                           0
#define     ENC_CC_CTL_CCADD_MASK                              0x0fff0000
#define     ENC_CC_CTL_CCADD_SHIFT                             16

#define ENC_XDS_DATA_REG(x)                                    (ENC_BASE(x) + 0x4C)
#define ENC_XDS_DATA_INDEX                                     19
#define     ENC_XDS_DATA_XDSB1_MASK                            0x000000ff
#define     ENC_XDS_DATA_XDSB1_SHIFT                           0
#define     ENC_XDS_DATA_XDSB2_MASK                            0x0000ff00
#define     ENC_XDS_DATA_XDSB2_SHIFT                           8

#define ENC_CC_DATA_REG(x)                                     (ENC_BASE(x) + 0x50)
#define ENC_CC_DATA_INDEX                                      20
#define     ENC_CC_DATA_CCB1_MASK                              0x000000ff
#define     ENC_CC_DATA_CCB1_SHIFT                             0
#define     ENC_CC_DATA_CCB2_MASK                              0x0000ff00
#define     ENC_CC_DATA_CCB2_SHIFT                             8

#define ENC_XDS_CC_CTL_REG(x)                                  (ENC_BASE(x) + 0x54)
#define ENC_XDS_CC_CTL_INDEX                                   21
#define     ENC_XDS_CC_CTL_EWSSF1_MASK                         0x00000001
#define     ENC_XDS_CC_CTL_EWSSF1_SHIFT                        0
#define     ENC_XDS_CC_CTL_EWSSF2_MASK                         0x00000002
#define     ENC_XDS_CC_CTL_EWSSF2_SHIFT                        1
#define     ENC_XDS_CC_CTL_CCSEL_MASK                          0x000f0000
#define     ENC_XDS_CC_CTL_CCSEL_SHIFT                         16
#define     ENC_XDS_CC_CTL_XDSSEL_MASK                         0x00f00000
#define     ENC_XDS_CC_CTL_XDSSEL_SHIFT                        20
#define     ENC_XDS_CC_CTL_ECCGATE_MASK                        0x01000000
#define     ENC_XDS_CC_CTL_ECCGATE_SHIFT                       24
#define     ENC_XDS_CC_CTL_ECC_MASK                            0x02000000
#define     ENC_XDS_CC_CTL_ECC_SHIFT                           25
#define     ENC_XDS_CC_CTL_EXDS_MASK                           0x04000000
#define     ENC_XDS_CC_CTL_EXDS_SHIFT                          26

#define ENC_WS_DATA_REG(x)                                     (ENC_BASE(x) + 0x58)
#define ENC_WS_DATA_INDEX                                      22
#define     ENC_WS_DATA_WSDAT_MASK                             0x000fffff
#define     ENC_WS_DATA_WSDAT_SHIFT                            0

#define ENC_TTX_REQ_REG(x)                                     (ENC_BASE(x) + 0x5C)
#define ENC_TTX_REQ_INDEX                                      23
#define     ENC_TTX_REQ_CTL_TTXHS_MASK                         0x000007ff
#define     ENC_TTX_REQ_CTL_TTXHS_SHIFT                        0
#define     ENC_TTX_REQ_CTL_TTXHE_MASK                         0x07ff0000
#define     ENC_TTX_REQ_CTL_TTXHE_SHIFT                        16

#define ENC_TTX_F1_CTL_REG(x)                                  (ENC_BASE(x) + 0x60)
#define ENC_TTX_F1_CTL_INDEX                                   24
#define     ENC_TTX_F1_CTL_START_LINE_MASK                     0x000001ff
#define     ENC_TTX_F1_CTL_START_LINE_SHIFT                    0
#define     ENC_TTX_F1_CTL_END_LINE_MASK                       0x01ff0000
#define     ENC_TTX_F1_CTL_END_LINE_SHIFT                      16

#define ENC_TTX_F2_CTL_REG(x)                                  (ENC_BASE(x) + 0x64)
#define ENC_TTX_F2_CTL_INDEX                                   25
#define     ENC_TTX_F2_CTL_START_LINE_MASK                     0x000001ff
#define     ENC_TTX_F2_CTL_START_LINE_SHIFT                    0
#define     ENC_TTX_F2_CTL_END_LINE_MASK                       0x01ff0000
#define     ENC_TTX_F2_CTL_END_LINE_SHIFT                      16

#define ENC_TTX_LINE_CTL_REG(x)                                (ENC_BASE(x) + 0x68)
#define ENC_TTX_LINE_CTL_INDEX                                 26
#define     ENC_TTX_LINE_CTL_TTX_DIS_MASK                      0x0000ffff
#define     ENC_TTX_LINE_CTL_TTX_DIS_SHIFT                     0
#define     ENC_TTX_LINE_CTL_TXE_MASK                          0x40000000
#define     ENC_TTX_LINE_CTL_TXE_SHIFT                         30
#define     ENC_TTX_LINE_CTL_TXRM_MASK                         0x80000000
#define     ENC_TTX_LINE_CTL_TXRM_SHIFT                        31

#define ENC_YALT_LUMA_CTL_REG(x)                               (ENC_BASE(x) + 0x70)
#define ENC_YALT_LUMA_CTL_INDEX                                28
#define     ENC_YALT_LUMA_CTL_YALT_OFF_MASK                    0x000000ff
#define     ENC_YALT_LUMA_CTL_YALT_OFF_SHIFT                   0
#define     ENC_YALT_LUMA_CTL_YALT_SYNC_AMP_MASK               0x0000ff00
#define     ENC_YALT_LUMA_CTL_YALT_SYNC_AMP_SHIFT              8
#define     ENC_YALT_LUMA_CTL_M_YALT_MASK                      0x00ff0000
#define     ENC_YALT_LUMA_CTL_M_YALT_SHIFT                     16
#define     ENC_YALT_LUMA_CTL_YALT_PKFIL_SEL_MASK              0x03000000
#define     ENC_YALT_LUMA_CTL_YALT_PKFIL_SEL_SHIFT             24
#define     ENC_YALT_LUMA_CTL_YALT_FIL_SEL_MASK                0x04000000
#define     ENC_YALT_LUMA_CTL_YALT_FIL_SEL_SHIFT               26
#define     ENC_YALT_LUMA_CTL_Y_SELECT_MASK                    0x80000000
#define     ENC_YALT_LUMA_CTL_Y_SELECT_SHIFT                   31

#else
/* rev B registers */
#define ENCTOP_DAC_STATUS_REG                                  (ENCTOP_BASE + 0x00)
#define     ENCTOP_DAC_STS_MONSTAT_A_MASK                      0x00008000
#define     ENCTOP_DAC_STS_MONSTAT_A_SHIFT                     15
#define     ENCTOP_DAC_STS_MONSTAT_B_MASK                      0x00010000
#define     ENCTOP_DAC_STS_MONSTAT_B_SHIFT                     16
#define     ENCTOP_DAC_STS_MONSTAT_C_MASK                      0x00020000
#define     ENCTOP_DAC_STS_MONSTAT_C_SHIFT                     17
#define     ENCTOP_DAC_STS_MONSTAT_D_MASK                      0x00040000
#define     ENCTOP_DAC_STS_MONSTAT_D_SHIFT                     18
#define     ENCTOP_DAC_STS_MONSTAT_E_MASK                      0x00080000
#define     ENCTOP_DAC_STS_MONSTAT_E_SHIFT                     19
#define     ENCTOP_DAC_STS_MONSTAT_F_MASK                      0x00100000
#define     ENCTOP_DAC_STS_MONSTAT_F_SHIFT                     20
#define     ENCTOP_DAC_STS_MONSTAT_G_MASK                      0x00200000
#define     ENCTOP_DAC_STS_MONSTAT_G_SHIFT                     21
#define     ENCTOP_DAC_STS_MACROVISION_DEV_MASK                0x80000000
#define     ENCTOP_DAC_STS_MACROVISION_DEV_SHIFT               31

#define ENCTOP_RESET_REG                                       (ENCTOP_BASE + 0x04)
#define     ENCTOP_RESET_REG_RESET_MASK                        0x00000001
#define     ENCTOP_RESET_REG_RESET_SHIFT                       0

#define ENCTOP_SYNC_CHAN_REG                                   (ENCTOP_BASE + 0x08)
#define     ENCTOP_SYNC_CHAN_SYNC_MASK                         0x00000001
#define     ENCTOP_SYNC_CHAN_SYNC_SHIFT                        0
/* the following bits are only available from Rev C */
#define     ENCTOP_SYNC_CHAN_SIMUL_HDSD_CH0_MASK               0x00000030
#define     ENCTOP_SYNC_CHAN_SIMUL_HDSD_CH0_SHIFT              4
#define        ENCTOP_SYNC_CHAN_SIMUL_HDSD_CH0_DISABLED        0x00000000
#define        ENCTOP_SYNC_CHAN_SIMUL_HDSD_CH0_VS1GPP          0x00000010
#define        ENCTOP_SYNC_CHAN_SIMUL_HDSD_CH0_GPP             0x00000030
#define     ENCTOP_SYNC_CHAN_MODULATOR_SELECT_MASK             0x00000100
#define     ENCTOP_SYNC_CHAN_MODULATOR_SELECT_SHIFT            8
#define        ENCTOP_SYNC_CHAN_MODULATOR_SELECT_CH1           0x00000000
#define        ENCTOP_SYNC_CHAN_MODULATOR_SELECT_CH0           0x00000100

#define ENCTOP_DAC_ENABLE_REG                                  (ENCTOP_BASE + 0x0C)
#define     ENCTOP_DAC_ENABLE_ALL_DAC_MASK                     0x0000007F
#define     ENCTOP_DAC_ENABLE_ALL_DAC_SHIFT                    0
#define     ENCTOP_DAC_ENABLE_DAC_A_ENABLE_MASK                0x00000001
#define     ENCTOP_DAC_ENABLE_DAC_A_ENABLE_SHIFT               0
#define         ENCTOP_DAC_ENABLE_DAC_A_ENABLE                 (1<<0)
#define     ENCTOP_DAC_ENABLE_DAC_B_ENABLE_MASK                0x00000002
#define     ENCTOP_DAC_ENABLE_DAC_B_ENABLE_SHIFT               1
#define         ENCTOP_DAC_ENABLE_DAC_B_ENABLE                 (1UL<<1)
#define     ENCTOP_DAC_ENABLE_DAC_C_ENABLE_MASK                0x00000004
#define     ENCTOP_DAC_ENABLE_DAC_C_ENABLE_SHIFT               2
#define         ENCTOP_DAC_ENABLE_DAC_C_ENABLE                 (1UL<<2)
#define     ENCTOP_DAC_ENABLE_DAC_D_ENABLE_MASK                0x00000008
#define     ENCTOP_DAC_ENABLE_DAC_D_ENABLE_SHIFT               3
#define         ENCTOP_DAC_ENABLE_DAC_D_ENABLE                 (1UL<<3)
#define     ENCTOP_DAC_ENABLE_DAC_E_ENABLE_MASK                0x00000010
#define     ENCTOP_DAC_ENABLE_DAC_E_ENABLE_SHIFT               4
#define         ENCTOP_DAC_ENABLE_DAC_E_ENABLE                 (1UL<<4)
#define     ENCTOP_DAC_ENABLE_DAC_F_ENABLE_MASK                0x00000020
#define     ENCTOP_DAC_ENABLE_DAC_F_ENABLE_SHIFT               5
#define         ENCTOP_DAC_ENABLE_DAC_F_ENABLE                 (1<<5)
#define     ENCTOP_DAC_ENABLE_DAC_G_ENABLE_MASK                0x00000040
#define     ENCTOP_DAC_ENABLE_DAC_G_ENABLE_SHIFT               6
#define         ENCTOP_DAC_ENABLE_DAC_G_ENABLE                 (1<<6)
#define     ENCTOP_DAC_ENABLE_PDN_DEFG_MASK                    0x00020000
#define     ENCTOP_DAC_ENABLE_PDN_DEFG_SHIFT                   17
#define         ENCTOP_DAC_ENABLE_PDN_DEFG_ENABLE              (1UL<<17)
#define         ENCTOP_DAC_ENABLE_PDN_DEFG_DISABLE             (0UL<<17)
#define     ENCTOP_DAC_ENABLE_PDN_ABC_MASK                     0x00010000
#define     ENCTOP_DAC_ENABLE_PDN_ABC_SHIFT                    16
#define         ENCTOP_DAC_ENABLE_PDN_ABC_ENABLE               (1UL<<16)
#define         ENCTOP_DAC_ENABLE_PDN_ABC_DISABLE              (0UL<<16)
#define     ENCTOP_DAC_ENABLE_AUTO_CHECK_MASK                  0x40000000
#define     ENCTOP_DAC_ENABLE_AUTO_CHECK_SHIFT                 30
#define         ENCTOP_DAC_ENABLE_AUTO_CHECK_DISABLE           (0UL<<30)
#define         ENCTOP_DAC_ENABLE_AUTO_CHECK_ENABLE            (1UL<<30)
#define     ENCTOP_DAC_ENABLE_CHECK_STATUS_MASK                0x80000000
#define     ENCTOP_DAC_ENABLE_CHECK_STATUS_SHIFT               31
#define         ENCTOP_DAC_ENABLE_CHECK_STATUS                 (1UL<<31)
#define     ENCTOP_DAC_ENABLE_DAC_DEFG_MASK                    0x00000078
#define     ENCTOP_DAC_ENABLE_DAC_ABCDEF_MASK                  0x0000003F

#define ENCTOP_DAC_ABC_SEL_REG                                 (ENCTOP_BASE + 0x10)
#define    ENCTOP_DAC_ABC_SEL_A_MASK                           0x0000001F
#define    ENCTOP_DAC_ABC_SEL_A_SHIFT                          0
#define    ENCTOP_DAC_ABC_SEL_B_MASK                           0x00001F00
#define    ENCTOP_DAC_ABC_SEL_B_SHIFT                          8
#define    ENCTOP_DAC_ABC_SEL_C_MASK                           0x001F0000
#define    ENCTOP_DAC_ABC_SEL_C_SHIFT                          16

#define ENCTOP_DAC_DEFG_SEL_REG                                (ENCTOP_BASE + 0x14)
#define    ENCTOP_DAC_DEFG_SEL_D_MASK                          0x0000001F
#define    ENCTOP_DAC_DEFG_SEL_D_SHIFT                         0
#define    ENCTOP_DAC_DEFG_SEL_E_MASK                          0x00001F00
#define    ENCTOP_DAC_DEFG_SEL_E_SHIFT                         8
#define    ENCTOP_DAC_DEFG_SEL_F_MASK                          0x001F0000
#define    ENCTOP_DAC_DEFG_SEL_F_SHIFT                         16
#define    ENCTOP_DAC_DEFG_SEL_G_MASK                          0x1F000000
#define    ENCTOP_DAC_DEFG_SEL_G_SHIFT                         24

/* New for rev B  - individual dac selects */
#define DAC_SEL_HD_R_PR     0
#define DAC_SEL_HD_G_Y      1
#define DAC_SEL_HD_B_PB     2
#define DAC_SEL_CVBS_0      3
#define DAC_SEL_CVBS_DLY_0  4
#define DAC_SEL_Y_SVID_0    5
#define DAC_SEL_C_SVID_0    6
#define DAC_SEL_SD_Y_0      7
#define DAC_SEL_SD_PR_0     8
#define DAC_SEL_SD_PB_0     9
#define DAC_SEL_SD_R_0      10
#define DAC_SEL_SD_G_0      11
#define DAC_SEL_SD_B_0      12
#define DAC_SEL_CVBS_1      13
#define DAC_SEL_CVBS_DLY_1  14
#define DAC_SEL_Y_SVID_1    15
#define DAC_SEL_C_SVID_1    16
#define DAC_SEL_SD_Y_1      17
#define DAC_SEL_SD_PR_1     18
#define DAC_SEL_SD_PB_1     19
#define DAC_SEL_SD_R_1      20
#define DAC_SEL_SD_G_1      21
#define DAC_SEL_SD_B_1      22

#define HHSTOP_BASE                                            0xE05D0200

#define HHSTOP_RESET_REG                                       (HHSTOP_BASE + 0x04)
#define     HHSTOP_RESET_TIMING_RESET_MASK                     0x00000002
#define     HHSTOP_RESET_TIMING_RESET_SHIFT                    1

#define HHSTOP_RASTER_FORMAT_REG                               (HHSTOP_BASE + 0x0c)
#define     HHSTOP_RASTER_FORMAT_MASK                          0x000000ff
#define     HHSTOP_RASTER_FORMAT_SHIFT                         0
#define     HHSTOP_RASTER_FORMAT_480I                          0x00
#define     HHSTOP_RASTER_FORMAT_576I                          0x01
#define     HHSTOP_RASTER_FORMAT_480P                          0x04
#define     HHSTOP_RASTER_FORMAT_576P                          0x05
#define     HHSTOP_RASTER_FORMAT_720P                          0x06
#define     HHSTOP_RASTER_FORMAT_1080I                         0x0a
#define     HHSTOP_RASTER_FORMAT_1080I59HZ                     0x8a

#define HHSTOP_HACTIVE_REG                                     (HHSTOP_BASE + 0x10)
#define     HHSTOP_HACTIVE_HACTIVE_MASK                        0x00000fff
#define     HHSTOP_HACTIVE_HACTIVE_SHIFT                       0
#define     HHSTOP_HACTIVE_HCLK_MASK                           0x0fff0000
#define     HHSTOP_HACTIVE_HCLK_SHIFT                          16

#define HHSTOP_HBLANK_REG                                      (HHSTOP_BASE + 0x14)
#define     HHSTOP_HBLANK_HBLANK_MASK                          0x000007ff
#define     HHSTOP_HBLANK_HBLANK_SHIFT                         0

#define HHSTOP_VACTIVE_REG                                     (HHSTOP_BASE + 0x18)
#define     HHSTOP_VACTIVE_VACTIVE_MASK                        0x000007ff
#define     HHSTOP_VACTIVE_VACTIVE_SHIFT                       0
#define     HHSTOP_VACTIVE_VERT_LINES_MASK                     0x07ff0000
#define     HHSTOP_VACTIVE_VERT_LINES_SHIFT                    16

#define HHSTOP_VBLANK_REG                                      (HHSTOP_BASE + 0x1c)
#define     HHSTOP_VBLANK_VBLANK_MASK                          0x000003ff
#define     HHSTOP_VBLANK_VBLANK_SHIFT                         0

#define HHSTOP_CBAR_REG                                        (HHSTOP_BASE + 0x20)
#define     HHSTOP_CBAR_EACTIVE_MASK                           0x00000001
#define     HHSTOP_CBAR_EACTIVE_SHIFT                          0
#define         HHSTOP_CBAR_EACTIVE_BLACK_BURST                (0UL<<0)
#define         HHSTOP_CBAR_EACTIVE_ENABLE_NORMAL              (1UL<<0)
#define     HHSTOP_CBAR_ECBAR_MASK                             0x00000002
#define     HHSTOP_CBAR_ECBAR_SHIFT                            1
#define         HHSTOP_CBAR_ECBAR_NORMAL                       (0UL<<1)
#define         HHSTOP_CBAR_ECBAR_ENABLE                       (1UL<<1)
#define     HHSTOP_CBAR_BLUEFIELD_MASK                         0x00000004
#define     HHSTOP_CBAR_BLUEFIELD_SHIFT                        2
#define         HHSTOP_CBAR_BLUEFIELD_NORMAL                   (0UL<<2)
#define         HHSTOP_CBAR_BLUEFIELD_ENABLE                   (1UL<<2)
#define     HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_MASK               0x00000008
#define     HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_SHIFT              3
#define         HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_NORMAL         (0UL<<3)
#define         HHSTOP_CBAR_BLUEFIELD_HDCP_FAIL_ENABLE         (1UL<<3)


#define HDENC_BASE                                             0xE05D0200

#define HDENC_CSC_SEL_REG                                      (HDENC_BASE + 0x00)
#define     HDENC_CSC_SEL_MASK                                 0x0000000f
#define     HDENC_CSC_SEL_SHIFT                                0
#define         HDENC_CSC_SD_IN_SDYCRCB_OUT                    0x0
#define         HDENC_CSC_SD_IN_HDYCRCB_OUT                    0x1
#define         HDENC_CSC_SD_IN_RBG_OUT                        0x2
#define         HDENC_CSC_SD_IN_LTD_RBG_OUT                    0x6
#define         HDENC_CSC_HD_IN_HDYCRCB_OUT                    0x9
#define         HDENC_CSC_HD_IN_RGB_OUT                        0xA  
#define         HDENC_CSC_HD_IN_LTD_RGB_OUT                    0xE 
#define     HDENC_CSC_SEL_DISABLE_PRPB_MASK                    0x00000010
#define     HDENC_CSC_SEL_DISABLE_PRPB_SHIFT                   4 

#define HDENC_CSC_GAIN_REG                                     (HDENC_BASE + 0x04)
#define     HDENC_CSC_GAIN_GY_MASK                             0x000000ff
#define     HDENC_CSC_GAIN_GY_SHIFT                            0
#define     HDENC_CSC_GAIN_RPR_MASK                            0x0000ff00
#define     HDENC_CSC_GAIN_RPR_SHIFT                           8
#define     HDENC_CSC_GAIN_BPB_MASK                            0x00ff0000
#define     HDENC_CSC_GAIN_BPB_SHIFT                           16


#define HDENC_SYNC_CONTROL_REG                                 (HDENC_BASE + 0x08)
#define     HDENC_SYNC_CTL_ALL_SYNC_MASK                       0x00000007
#define     HDENC_SYNC_CTL_ALL_SYNC_SHIFT                      0
#define         HDENC_SYNC_CTL_ALL_SYNC_ENABLE                 (0<<0)
#define         HDENC_SYNC_CTL_ALL_SYNC_DISABLE                (7<<0)
#define     HDENC_SYNC_CTL_GY_SYNC_DISABLE_MASK                0x00000001
#define     HDENC_SYNC_CTL_GY_SYNC_DISABLE_SHIFT               0
#define     HDENC_SYNC_CTL_RPR_SYNC_DISABLE_MASK               0x00000002
#define     HDENC_SYNC_CTL_RPR_SYNC_DISABLE_SHIFT              1
#define     HDENC_SYNC_CTL_BPB_SYNC_DISABLE_MASK               0x00000004
#define     HDENC_SYNC_CTL_BPB_SYNC_DISABLE_SHIFT              2

#define HDENC_CGMS_WSS_ENABLE_REG                              (HDENC_BASE + 0x0c)
#define     HDENC_CGMS_WSS_WSSINC_MASK                         0x000fffff
#define     HDENC_CGMS_WSS_WSSINC_SHIFT                        0
#define     HDENC_CGMS_WSS_EN_F1_MASK                          0x40000000
#define     HDENC_CGMS_WSS_EN_F1_SHIFT                         30
#define     HDENC_CGMS_WSS_EN_F2_MASK                          0x80000000
#define     HDENC_CGMS_WSS_EN_F2_SHIFT                         31

#define HDENC_CGMS_WSS_DATA_REG                                (HDENC_BASE + 0x10)
#define     HDENC_CGMS_WSS_DATA_MASK                           0x001ffffe
#define     HDENC_CGMS_WSS_DATA_SHIFT                          1

#define ENC_BASE_0       0xE05D0100
#define ENC_BASE_1       0xE05D0300 
#define ENC_BASE_0_AUX   0xE05D0500 /* revC and beyond */
#define ENC_TIM_GEN_BASE(x)      ((x==CNXT_TVENC_UNIT_HD)?ENC_BASE_0:((x==CNXT_TVENC_UNIT_SD)?ENC_BASE_1:ENC_BASE_0_AUX))
#define ENC_BASE(x)              ((x==CNXT_TVENC_UNIT_SD)?ENC_BASE_1:ENC_BASE_0)

/* SD Encoder registers */
#define ENC_RESET_REG(x)                                       (ENC_TIM_GEN_BASE(x) + 0x00)
#define ENC_RESET_INDEX                                        0
#define     ENC_RESET_TIMING_RESET_MASK                        0x00000001
#define     ENC_RESET_TIMING_RESET_SHIFT                       0

#define ENC_RASTER_REG(x)                                      (ENC_TIM_GEN_BASE(x) + 0x04)
#define ENC_RASTER_INDEX                                       1
#define     ENC_RASTER_FORMAT_MASK                             0x000000FF
#define     ENC_RASTER_FORMAT_SHIFT                            0
#define         ENC_RASTER_FORMAT_480I                         0x10
#define         ENC_RASTER_FORMAT_PAL_M                        0x50
#define         ENC_RASTER_FORMAT_PAL_B                        0x61
#define         ENC_RASTER_FORMAT_576I                         ENC_RASTER_FORMAT_PAL_B
#define         ENC_RASTER_FORMAT_SECAM                        0xA1
#define         ENC_RASTER_FORMAT_480P                         0x04
#define         ENC_RASTER_FORMAT_576P                         0x05
#define         ENC_RASTER_FORMAT_720P                         0x06
#define         ENC_RASTER_FORMAT_720P_50HZ                    0x17
#define         ENC_RASTER_FORMAT_1080I                        0x0A
#define         ENC_RASTER_FORMAT_1080I_50HZ                   0x1B

#define     ENC_RASTER_EACTIVE_MASK                            0x00000100
#define     ENC_RASTER_EACTIVE_SHIFT                           8
#define         ENC_RASTER_EACTIVE_BLACK_BURST                 (0UL<<8)
#define         ENC_RASTER_EACTIVE_NORMAL                      (1UL<<8)
#define     ENC_RASTER_ECBAR_MASK                              0x00000200
#define     ENC_RASTER_ECBAR_SHIFT                             9
#define         ENC_RASTER_ECBAR_NORMAL                        (0UL<<9)
#define         ENC_RASTER_ECBAR_ENABLE                        (1UL<<9)
#define     ENC_RASTER_BLUEFIELD_MASK                          0x00000400
#define     ENC_RASTER_BLUEFIELD_SHIFT                         10
#define         ENC_RASTER_BLUEFIELD_NORMAL                    (0UL<<10)
#define         ENC_RASTER_BLUEFIELD_ENABLE                    (1UL<<10)
#define     ENC_RASTER_BLUEFIELD_HDCP_FAIL_MASK                0x00000800
#define     ENC_RASTER_BLUEFIELD_HDCP_FAIL_SHIFT               11
#define         ENC_RASTER_BLUEFIELD_HDCP_FAIL_NORMAL          (0UL<<11)
#define         ENC_RASTER_BLUEFIELD_HDCP_FAIL_ENABLE          (1UL<<11)

#define ENC_HCLK_REG(x)                                        (ENC_TIM_GEN_BASE(x) + 0x08)
#define ENC_HCLK_INDEX                                         2
#define     ENC_HCLK_HCLK_MASK                                 0x00000fff
#define     ENC_HCLK_HCLK_SHIFT                                0

#define ENC_HACTIVE_REG(x)                                     (ENC_TIM_GEN_BASE(x) + 0x0C)
#define ENC_HACTIVE_INDEX                                      3
#define     ENC_HACTIVE_HBLANK_MASK                            0x000007FF
#define     ENC_HACTIVE_HBLANK_SHIFT                           0
#define     ENC_HACTIVE_HACTIVE_MASK                           0x07FF0000
#define     ENC_HACTIVE_HACTIVE_SHIFT                          16

#define ENC_VACTIVE_REG(x)                                     (ENC_TIM_GEN_BASE(x) + 0x10)
#define ENC_VACTIVE_INDEX                                      4
#define     ENC_VACTIVE_VBLANK_MASK                            0x000003FF
#define     ENC_VACTIVE_VBLANK_SHIFT                           0
#define     ENC_VACTIVE_VACTIVE_MASK                           0x03FF0000
#define     ENC_VACTIVE_VACTIVE_SHIFT                          16

#define ENC_CONTROL0_REG(x)                                    (ENC_BASE(x)+ 0x14)
#define ENC_CONTROL0_INDEX                                     5
#define     ENC_CTL0_ALL_MASK                                  0x0000773F
#define     ENC_CTL0_LUMA_FIL_SEL_MASK                         0x00000007
#define     ENC_CTL0_LUMA_FIL_SEL_SHIFT                        0
#define     ENC_CTL0_CROSS_FIL_MASK                            0x00000008
#define     ENC_CTL0_CROSS_FIL_SHIFT                           3
#define         ENC_CTL0_CROSS_FIL_APPLY                       (0UL<<3)
#define         ENC_CTL0_CROSS_FIL_BYPASS                      (1UL<<3)
#define     ENC_CTL0_ECLIP_MASK                                0x00000010
#define     ENC_CTL0_ECLIP_SHIFT                               4
#define         ENC_CTL0_ECLIP_NORMAL                          (0UL<<4)
#define         ENC_CTL0_ECLIP_ENABLE                          (1UL<<4)
#define     ENC_CTL0_CVBSD_INV_MASK                            0x00000020
#define     ENC_CTL0_CVBSD_INV_SHIFT                           5
#define         ENC_CTL0_CVBSD_INV_NORMAL                      (0UL<<5)
#define         ENC_CTL0_CVBSD_INV_INVERT                      (1UL<<5)
#define     ENC_CTL0_CHROMA_BW_MASK                            0x00000100
#define     ENC_CTL0_CHROMA_BW_SHIFT                           8
#define         ENC_CTL0_CHROMA_BW_NORMAL                      (0UL<<8)
#define         ENC_CTL0_CHROMA_BW_WIDE                        (1UL<<8)
#define     ENC_CTL0_CHROMA_DISABLE_MASK                       0x00000200
#define     ENC_CTL0_CHROMA_DISABLE_SHIFT                      9
#define         ENC_CTL0_CHROMA_NORMAL                         (0UL<<9)
#define         ENC_CTL0_CHROMA_DISABLE                        (1UL<<9)
#define     ENC_CTL0_SC_RESET_MASK                             0x00000400
#define     ENC_CTL0_SC_RESET_SHIFT                            10
#define         ENC_CTL0_SC_RESET_AT_BEG_COLOR_FIELD_SEQ       (0UL<<10)
#define         ENC_CTL0_SC_RESET_DISABLE                      (1UL<<10)
#define     ENC_CTL0_FIELD_ID_MASK                             0x00001000
#define     ENC_CTL0_FIELD_ID_SHIFT                            12
#define         ENC_CTL0_FIELD_ID_DISABLE                      (0UL<<12)
#define         ENC_CTL0_FIELD_ID_ENABLE                       (1UL<<12)
#define     ENC_CTL0_SC_PATTERN_MASK                           0x00002000
#define     ENC_CTL0_SC_PATTERN_SHIFT                          13
#define         ENC_CTL0_SC_PATTERN_0_0_180_0_0_180            (0UL<<13)
#define         ENC_CTL0_SC_PATTERN_0_0_0_180_180_180          (1UL<<13)
#define     ENC_CTL0_PROG_SC_MASK                              0x00004000
#define     ENC_CTL0_PROG_SC_SHIFT                             14
#define         ENC_CTL0_PROG_SC_LINES_23_310_AND_336_623      (0UL<<14)
#define         ENC_CTL0_PROG_SC_LINES_DEF_BY_VBLANK_VACTIVE   (1UL<<14)

#define ENC_HORIZONTAL_TIMING_REG(x)                           (ENC_BASE(x) + 0x18)
#define ENC_HORIZONTAL_TIMING_INDEX                            6
#define     ENC_HORZ_TIMING_HBURST_END_MASK                    0x000000ff
#define     ENC_HORZ_TIMING_HBURST_END_SHIFT                   0
#define     ENC_HORZ_TIMING_HBURST_BEG_MASK                    0x0000ff00
#define     ENC_HORZ_TIMING_HBURST_BEG_SHIFT                   8
#define     ENC_HORZ_TIMING_AHSYNCWIDTH_MASK                   0x00ff0000
#define     ENC_HORZ_TIMING_AHSYNCWIDTH_SHIFT                  16

#define ENC_RGB_MULT_REG(x)                                    (ENC_BASE(x) + 0x1C)
#define ENC_RGB_MULT_INDEX                                     7
#define     ENC_RGB_MULT_MCOMPR_MASK                           0x000000ff
#define     ENC_RGB_MULT_MCOMPR_SHIFT                          0
#define     ENC_RGB_MULT_MCOMPG_MASK                           0x0000ff00
#define     ENC_RGB_MULT_MCOMPG_SHIFT                          8
#define     ENC_RGB_MULT_MCOMPB_MASK                           0x00ff0000
#define     ENC_RGB_MULT_MCOMPB_SHIFT                          16

#define ENC_YPRPB_MULT_REG(x)                                  (ENC_BASE(x) + 0x20)
#define ENC_YPRPB_MULT_INDEX                                   8
#define     ENC_YPRPB_MULT_MCOMPY_MASK                         0x000000ff
#define     ENC_YPRPB_MULT_MCOMPY_SHIFT                        0
#define     ENC_YPRPB_MULT_MCOMPPR_MASK                        0x0000ff00
#define     ENC_YPRPB_MULT_MCOMPPR_SHIFT                       8
#define     ENC_YPRPB_MULT_MCOMPPB_MASK                        0x00ff0000
#define     ENC_YPRPB_MULT_MCOMPPB_SHIFT                       16

#define ENC_AMPLITUDE_REG(x)                                   ENC_BASE(x) + 0x24)
#define ENC_AMPLITUDE_INDEX                                    9
#define     ENC_AMPLITUDE_ALL_MASK                             0x00ffffff
#define     ENC_AMP_BURST_AMP_MASK                             0x000000ff
#define     ENC_AMP_BURST_AMP_SHIFT                            0
#define     ENC_AMP_SYNC_AMP_MASK                              0x0000ff00
#define     ENC_AMP_SYNC_AMP_SHIFT                             8
#define     ENC_AMP_SC_AMP_MASK                                0x00ff0000
#define     ENC_AMP_SC_AMP_SHIFT                               16

#define ENC_YCRCB_MULTIPLICATION_REG(x)                        (ENC_BASE(x) + 0x28)
#define ENC_YCRCB_MULTIPLICATION_INDEX                         10
#define     ENC_YCRCB_MULT_MCR_MASK                            0x000000ff
#define     ENC_YCRCB_MULT_MCR_SHIFT                           0
#define     ENC_YCRCB_MULT_MCB_MASK                            0x0000ff00
#define     ENC_YCRCB_MULT_MCB_SHIFT                           8
#define     ENC_YCRCB_MULT_MY_MASK                             0x00ff0000
#define     ENC_YCRCB_MULT_MY_SHIFT                            16
#define     ENC_YCRCB_MULT_YDELAY_MASK                         0x07000000
#define     ENC_YCRCB_MULT_YDELAY_SHIFT                        24
#define     ENC_YCRCB_MULT_MOD_YDELAY_MASK                     0xf0000000
#define     ENC_YCRCB_MULT_MOD_YDELAY_SHIFT                    28

#define ENC_YALT_LUMA_CTL_REG(x)                               (ENC_BASE(x) + 0x2C)
#define ENC_YALT_LUMA_CTL_INDEX                                11
#define     ENC_YALT_LUMA_CTL_YALT_OFF_MASK                    0x000000ff
#define     ENC_YALT_LUMA_CTL_YALT_OFF_SHIFT                   0
#define     ENC_YALT_LUMA_CTL_YALT_SYNC_AMP_MASK               0x0000ff00
#define     ENC_YALT_LUMA_CTL_YALT_SYNC_AMP_SHIFT              8
#define     ENC_YALT_LUMA_CTL_M_YALT_MASK                      0x00ff0000
#define     ENC_YALT_LUMA_CTL_M_YALT_SHIFT                     16
#define     ENC_YALT_LUMA_CTL_YALT_FIL_SEL_MASK                0x07000000
#define     ENC_YALT_LUMA_CTL_YALT_FIL_SEL_SHIFT               26
#define     ENC_YALT_LUMA_CTL_Y_SELECT_MASK                    0x80000000
#define     ENC_YALT_LUMA_CTL_Y_SELECT_SHIFT                   31

#define ENC_SECAM_DR_REG(x)                                    (ENC_BASE(x) + 0x30)
#define ENC_SECAM_DR_INDEX                                     12
#define     ENC_SECAM_DR_MASK                                  0xffffffff
#define     ENC_SECAM_DR_SHIFT                                 0

#define ENC_SECAM_DB_REG(x)                                    (ENC_BASE(x) + 0x34)
#define ENC_SECAM_DB_INDEX                                     13
#define     ENC_SECAM_DB_MASK                                  0xffffffff
#define     ENC_SECAM_DB_SHIFT                                 0

#define ENC_DR_RANGE_REG(x)                                    (ENC_BASE(x) + 0x38)
#define ENC_DR_RANGE_INDEX                                     14
#define     ENC_DR_RANGE_MIN_MASK                              0x000007ff
#define     ENC_DR_RANGE_MIN_SHIFT                             0
#define     ENC_DR_RANGE_MAX_MASK                              0x07ff0000
#define     ENC_DR_RANGE_MAX_SHIFT                             16

#define ENC_DB_RANGE_REG(x)                                    (ENC_BASE(x) + 0x3C)
#define ENC_DB_RANGE_INDEX                                     15
#define     ENC_DB_RANGE_MIN_MASK                              0x000007ff
#define     ENC_DB_RANGE_MIN_SHIFT                             0
#define     ENC_DB_RANGE_MAX_MASK                              0x07ff0000
#define     ENC_DB_RANGE_MAX_SHIFT                             16

#define ENC_HUE_BRIGHT_CTL_REG(x)                              (ENC_BASE(x) + 0x40)
#define ENC_HUE_BRIGHT_CTL_INDEX                               16
#define     ENC_HUEBRICTL_HUEADJ_MASK                          0x000000ff
#define     ENC_HUEBRICTL_HUEADJ_SHIFT                         0
#define     ENC_HUEBRICTL_PHASEOFF_MASK                        0x0000ff00
#define     ENC_HUEBRICTL_PHASEOFF_SHIFT                       8
#define     ENC_HUEBRICTL_YOFF_MASK                            0x00ff0000
#define     ENC_HUEBRICTL_YOFF_SHIFT                           16

#define ENC_CHROMA_CTL_REG(x)                                  (ENC_BASE(x) + 0x44)
#define ENC_CHROMA_CTL_INDEX                                   17
#define     ENC_CHROMA_CTL_MULT_UU_MASK                        0x000000ff
#define     ENC_CHROMA_CTL_MULT_UU_SHIFT                       0
#define     ENC_CHROMA_CTL_MULT_VU_MASK                        0x0000ff00
#define     ENC_CHROMA_CTL_MULT_VU_SHIFT                       8
#define     ENC_CHROMA_CTL_MULT_UV_MASK                        0x00ff0000
#define     ENC_CHROMA_CTL_MULT_UV_SHIFT                       16
#define     ENC_CHROMA_CTL_MULT_VV_MASK                        0xff000000
#define     ENC_CHROMA_CTL_MULT_VV_SHIFT                       24

#define ENC_CC_CTL_REG(x)                                      (ENC_BASE(x) + 0x48)
#define ENC_CC_CTL_INDEX                                       18
#define     ENC_CC_CTL_CCSTART_MASK                            0x000001ff
#define     ENC_CC_CTL_CCSTART_SHIFT                           0
#define     ENC_CC_CTL_CCADD_MASK                              0x0fff0000
#define     ENC_CC_CTL_CCADD_SHIFT                             16

#define ENC_XDS_DATA_REG(x)                                    (ENC_BASE(x) + 0x4C)
#define ENC_XDS_DATA_INDEX                                     19
#define     ENC_XDS_DATA_XDSB1_MASK                            0x000000ff
#define     ENC_XDS_DATA_XDSB1_SHIFT                           0
#define     ENC_XDS_DATA_XDSB2_MASK                            0x0000ff00
#define     ENC_XDS_DATA_XDSB2_SHIFT                           8

#define ENC_CC_DATA_REG(x)                                     (ENC_BASE(x) + 0x50)
#define ENC_CC_DATA_INDEX                                      20
#define     ENC_CC_DATA_CCB1_MASK                              0x000000ff
#define     ENC_CC_DATA_CCB1_SHIFT                             0
#define     ENC_CC_DATA_CCB2_MASK                              0x0000ff00
#define     ENC_CC_DATA_CCB2_SHIFT                             8

#define ENC_XDS_CC_CTL_REG(x)                                  (ENC_BASE(x) + 0x54)
#define ENC_XDS_CC_CTL_INDEX                                   21
#define     ENC_XDS_CC_CTL_EWSSF1_MASK                         0x00000001
#define     ENC_XDS_CC_CTL_EWSSF1_SHIFT                        0
#define     ENC_XDS_CC_CTL_EWSSF2_MASK                         0x00000002
#define     ENC_XDS_CC_CTL_EWSSF2_SHIFT                        1
#define     ENC_XDS_CC_CTL_CCSEL_MASK                          0x000f0000
#define     ENC_XDS_CC_CTL_CCSEL_SHIFT                         16
#define     ENC_XDS_CC_CTL_XDSSEL_MASK                         0x00f00000
#define     ENC_XDS_CC_CTL_XDSSEL_SHIFT                        20
#define     ENC_XDS_CC_CTL_ECCGATE_MASK                        0x01000000
#define     ENC_XDS_CC_CTL_ECCGATE_SHIFT                       24
#define     ENC_XDS_CC_CTL_ECC_MASK                            0x02000000
#define     ENC_XDS_CC_CTL_ECC_SHIFT                           25
#define     ENC_XDS_CC_CTL_EXDS_MASK                           0x04000000
#define     ENC_XDS_CC_CTL_EXDS_SHIFT                          26

#define ENC_WS_DATA_REG(x)                                     (ENC_BASE(x) + 0x58)
#define ENC_WS_DATA_INDEX                                      22
#define     ENC_WS_DATA_WSDAT_MASK                             0x000fffff
#define     ENC_WS_DATA_WSDAT_SHIFT                            0

#define ENC_TTX_REQ_REG(x)                                     (ENC_BASE(x) + 0x5C)
#define ENC_TTX_REQ_INDEX                                      23
#define     ENC_TTX_REQ_CTL_TTXHS_MASK                         0x000007ff
#define     ENC_TTX_REQ_CTL_TTXHS_SHIFT                        0
#define     ENC_TTX_REQ_CTL_TTXHE_MASK                         0x07ff0000
#define     ENC_TTX_REQ_CTL_TTXHE_SHIFT                        16

#define ENC_TTX_F1_CTL_REG(x)                                  (ENC_BASE(x) + 0x60)
#define ENC_TTX_F1_CTL_INDEX                                   24
#define     ENC_TTX_F1_CTL_START_LINE_MASK                     0x000001ff
#define     ENC_TTX_F1_CTL_START_LINE_SHIFT                    0
#define     ENC_TTX_F1_CTL_END_LINE_MASK                       0x01ff0000
#define     ENC_TTX_F1_CTL_END_LINE_SHIFT                      16

#define ENC_TTX_F2_CTL_REG(x)                                  (ENC_BASE(x) + 0x64)
#define ENC_TTX_F2_CTL_INDEX                                   25
#define     ENC_TTX_F2_CTL_START_LINE_MASK                     0x000001ff
#define     ENC_TTX_F2_CTL_START_LINE_SHIFT                    0
#define     ENC_TTX_F2_CTL_END_LINE_MASK                       0x01ff0000
#define     ENC_TTX_F2_CTL_END_LINE_SHIFT                      16

#define ENC_TTX_LINE_CTL_REG(x)                                (ENC_BASE(x) + 0x68)
#define ENC_TTX_LINE_CTL_INDEX                                 26
#define     ENC_TTX_LINE_CTL_TTX_DIS_MASK                      0x0000ffff
#define     ENC_TTX_LINE_CTL_TTX_DIS_SHIFT                     0
#define     ENC_TTX_LINE_CTL_TXE_MASK                          0x40000000
#define     ENC_TTX_LINE_CTL_TXE_SHIFT                         30
#define     ENC_TTX_LINE_CTL_TXRM_MASK                         0x80000000
#define     ENC_TTX_LINE_CTL_TXRM_SHIFT                        31

#endif /* #if ISTRINITYREVA */

#define HDMI_BASE                                              0xE05D0800

#if ISTRINITYREVA
#define HDMI_CONFIG_REG                                        (HDMI_BASE + 0x040)
#define     HDMI_CONFIG_HDMI_DVI_N_MASK                        0x00000001
#define     HDMI_CONFIG_HDMI_DVI_N_SHIFT                       0
#define        HDMI_CONFIG_HDMI_ENABLE                         ((1UL)<<0)
#define        HDMI_CONFIG_DVI_ENABLE                          ((0UL)<<0)
#define     HDMI_CONFIG_AUDIO_LAYOUT_MASK                      0x00000002
#define     HDMI_CONFIG_AUDIO_LAYOUT_SHIFT                     1
#define     HDMI_CONFIG_CRC_LSB_OUT_MASK                       0x00000008
#define     HDMI_CONFIG_CRC_LSB_OUT_SHIFT                      3
#define     HDMI_CONFIG_CTS_CTRL_MASK                          0x00000030
#define     HDMI_CONFIG_CTS_CTRL_SHIFT                         4
#define     HDMI_CONFIG_CRC_LSB_EN_MASK                        0x00000040
#define     HDMI_CONFIG_CRC_LSB_EN_SHIFT                       6
#define     HDMI_CONFIG_HOTPLUG_DIS_MASK                       0x00000080
#define     HDMI_CONFIG_HOTPLUG_DIS_SHIFT                      7

#define HDMI_PACKET_REQUEST_REG                                (HDMI_BASE + 0x044)
#define     HDMI_PACKET_REQ_REGEN_REQ_MASK                     0x00000001
#define     HDMI_PACKET_REQ_REGEN_REQ_SHIFT                    0
#define     HDMI_PACKET_REQ_AV_MUTE_REQ_MASK                   0x00000002
#define     HDMI_PACKET_REQ_AV_MUTE_REQ_SHIFT                  1
#define     HDMI_PACKET_REQ_AV_MUTE_EN_MASK                    0x00000004
#define     HDMI_PACKET_REQ_AV_MUTE_EN_SHIFT                   2

#define HDMI_STATUS_REG                                        (HDMI_BASE + 0x048)
#define     HDMI_STATUS_HOTPLUG_MASK                           0x00000002
#define     HDMI_STATUS_HOTPLUG_SHIFT                          1
#define     HDMI_STATUS_MON_SENSE_MASK                         0x00000004
#define     HDMI_STATUS_MON_SENSE_SHIFT                        2
#define     HDMI_STATUS_NULL_PKT_XFER_MASK                     0x00000020
#define     HDMI_STATUS_NULL_PKT_XFER_SHIFT                    5
#define     HDMI_STATUS_AV_MUTED_MASK                          0x00000040
#define     HDMI_STATUS_AV_MUTED_SHIFT                         6
#define     HDMI_STATUS_CLOCK_PKT_REQ_MASK                     0x00000080
#define     HDMI_STATUS_CLOCK_PKT_REQ_SHIFT                    7

#define HDMI_FIFO_STATUS_REG                                   (HDMI_BASE + 0x04C)
#define     HDMI_FIFO_STATUS_AUDIO_OCC_MASK                    0x0000000f
#define     HDMI_FIFO_STATUS_AUDIO_OCC_SHIFT                   0
#define     HDMI_FIFO_STATUS_INFO_FULL_MASK                    0x00000080
#define     HDMI_FIFO_STATUS_INFO_FULL_SHIFT                   7

#define HDMI_LINK_CONTROL_00_REG                               (HDMI_BASE + 0x050)
#define     HDMI_LINK_CTL00_DELAY_VAL_MASK                     0x0000000f
#define     HDMI_LINK_CTL00_DELAY_VAL_SHIFT                    0
#define     HDMI_LINK_CTL00_HDMI_TP_MASK                       0x000000c0
#define     HDMI_LINK_CTL00_HDMI_TP_SHIFT                      6

#define HDMI_LINK_CONTROL_01_REG                               (HDMI_BASE + 0x054)
#define     HDMI_LINK_CTL01_CTL0_MASK                          0x00000001
#define     HDMI_LINK_CTL01_CTL0_SHIFT                         0
#define     HDMI_LINK_CTL01_CTL01_MASK                         0x00000002
#define     HDMI_LINK_CTL01_CTL01_SHIFT                        1
#define     HDMI_LINK_CTL01_CTL02_MASK                         0x00000004
#define     HDMI_LINK_CTL01_CTL02_SHIFT                        2
#define     HDMI_LINK_CTL01_CTL03_MASK                         0x00000008
#define     HDMI_LINK_CTL01_CTL03_SHIFT                        3

#define HDMI_LINK_CONTROL_02_REG                               (HDMI_BASE + 0x058)
#define     HDMI_LINK_CTL02_A2H_L0IMP_MASK                     0x00000003
#define     HDMI_LINK_CTL02_A2H_L0IMP_SHIFT                    0
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE1_MASK                 0x00000010
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE1_SHIFT                4
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE2_MASK                 0x00000020
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE2_SHIFT                5
#define     HDMI_LINK_CTL02_A2H_L0HALF1_MASK                   0x00000040
#define     HDMI_LINK_CTL02_A2H_L0HALF1_SHIFT                  6
#define     HDMI_LINK_CTL02_A2H_L0HALF2_MASK                   0x00000080
#define     HDMI_LINK_CTL02_A2H_L0HALF2_SHIFT                  7

#define HDMI_LINK_CONTROL_03_REG                               (HDMI_BASE + 0x05c)
#define     HDMI_LINK_CTL03_A2H_L0STANDBY_MASK                 0x00000001
#define     HDMI_LINK_CTL03_A2H_L0STANDBY_SHIFT                0
#define      HDMI_LINK_CTL03_A2H_L0STANDBY_STANDBY             (1UL<<0)
#define      HDMI_LINK_CTL03_A2H_L0STANDBY_NORMAL              (0UL<<0)
#define     HDMI_LINK_CTL03_A2H_L0PWRDN_MASK                   0x00000002
#define     HDMI_LINK_CTL03_A2H_L0PWRDN_SHIFT                  1
#define      HDMI_LINK_CTL03_A2H_L0PWRDN_PWRDN                 (1UL<<1)
#define      HDMI_LINK_CTL03_A2H_L0PWRDN_NORMAL                (0UL<<1)
#define     HDMI_LINK_CTL03_A2H_L0SLEEP_MASK                   0x00000004
#define     HDMI_LINK_CTL03_A2H_L0SLEEP_SHIFT                  2
#define      HDMI_LINK_CTL03_A2H_L0SLEEP_SLEEP                 (1UL<<2)
#define      HDMI_LINK_CTL03_A2H_L0SLEEP_NORMAL                (0UL<<2)

#define HDMI_INFOFRAME_PORT_REG                                (HDMI_BASE + 0x070)
#define     HDMI_INFOFRAME_PORT_INFO_WR_DATA_MASK              0x000000ff
#define     HDMI_INFOFRAME_PORT_INFO_WR_DATA_SHIFT             0

#define HDMI_CRC_SEED_REG                                      (HDMI_BASE + 0x07c)
#define     HDMI_CRC_SEED_MASK                                 0x000000ff
#define     HDMI_CRC_SEED_SHIFT                                0

/* x is valid from 0~2 */
#define HDMI_AUDIO_N_REG(x)                                    (HDMI_BASE + 0x080 + (x)*4)
#define     HDMI_AUDIO_N_MASK                                  0x000000ff
#define     HDMI_AUDIO_N_SHIFT                                 0

/* x is valid from 0~2 */
#define HDMI_AUDIO_CTS1_REG(x)                                 (HDMI_BASE + 0x090 + (x)*4)
#define     HDMI_AUDIO_CTS1_MASK                               0x000000ff
#define     HDMI_AUDIO_CTS1_SHIFT                              0


/* x is valid from 0~2 */
#define HDMI_AUDIO_CTS2_REG(x)                                 (HDMI_BASE + 0x0A0 + (x)*4)
#define     HDMI_AUDIO_CTS2_MASK                               0x000000ff
#define     HDMI_AUDIO_CTS2_SHIFT                              0

/* x is valid from 0~2 */
#define HDMI_AUDIO_CTS3_REG(x)                                 (HDMI_BASE + 0x0B0 + (x)*4)
#define     HDMI_AUDIO_CTS3_MASK                               0x000000ff
#define     HDMI_AUDIO_CTS3_SHIFT                              0

#define HDMI_CSCONV_SEL_REG                                    (HDMI_BASE + 0x100)
#define     HDMI_CSCONV_SEL_MASK                               0x0000000f
#define     HDMI_CSCONV_SEL_SHIFT                              0

#define HDMI_GAIN_GYL_LO_REG                                   (HDMI_BASE + 0x104)
#define     HDMI_GAIN_GYL_LO_MASK                              0x000000c0
#define     HDMI_GAIN_GYL_LO_SHIFT                             6

#define HDMI_GAIN_GYL_HI_REG                                   (HDMI_BASE + 0x108)
#define     HDMI_GAIN_GYL_HI_MASK                              0x000000ff
#define     HDMI_GAIN_GYL_HI_SHIFT                             0

#define HDMI_GAIN_RPR_LO_REG                                   (HDMI_BASE + 0x10C)
#define     HDMI_GAIN_RPR_LO_MASK                              0x000000c0
#define     HDMI_GAIN_RPR_LO_SHIFT                             6

#define HDMI_GAIN_RPR_HI_REG                                   (HDMI_BASE + 0x110)
#define     HDMI_GAIN_RPR_HI_MASK                              0x000000ff
#define     HDMI_GAIN_RPR_HI_SHIFT                             0

#define HDMI_GAIN_BPB_LO_REG                                   (HDMI_BASE + 0x114)
#define     HDMI_GAIN_BPB_LO_MASK                              0x000000c0
#define     HDMI_GAIN_BPB_LO_SHIFT                             6

#define HDMI_GAIN_BPB_HI_REG                                   (HDMI_BASE + 0x118)
#define     HDMI_GAIN_BPB_HI_MASK                              0x000000ff
#define     HDMI_GAIN_BPB_HI_SHIFT                             0

#else
/* Rev B */
#define HDMI_LINK_CONTROL_00_REG                               (HDMI_BASE + 0x020)
#define     HDMI_LINK_CTL00_DELAY_VAL_MASK                     0x00000007
#define     HDMI_LINK_CTL00_DELAY_VAL_SHIFT                    0
#define     HDMI_LINK_CTL00_HDMI_TP_MASK                       0x000000c0
#define     HDMI_LINK_CTL00_HDMI_TP_SHIFT                      6

#define HDMI_LINK_CONTROL_01_REG                               (HDMI_BASE + 0x024)
#define     HDMI_LINK_CTL01_CTL0_MASK                          0x00000001
#define     HDMI_LINK_CTL01_CTL0_SHIFT                         0
#define     HDMI_LINK_CTL01_CTL01_MASK                         0x00000002
#define     HDMI_LINK_CTL01_CTL01_SHIFT                        1
#define     HDMI_LINK_CTL01_CTL02_MASK                         0x00000004
#define     HDMI_LINK_CTL01_CTL02_SHIFT                        2
#define     HDMI_LINK_CTL01_CTL03_MASK                         0x00000008
#define     HDMI_LINK_CTL01_CTL03_SHIFT                        3

#define HDMI_LINK_CONTROL_02_REG                               (HDMI_BASE + 0x028)
#define     HDMI_LINK_CTL02_A2H_L0IMP_MASK                     0x00000003
#define     HDMI_LINK_CTL02_A2H_L0IMP_SHIFT                    0
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE1_MASK                 0x00000010
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE1_SHIFT                4
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE2_MASK                 0x00000020
#define     HDMI_LINK_CTL02_A2H_L0DOUBLE2_SHIFT                5
#define     HDMI_LINK_CTL02_A2H_L0HALF1_MASK                   0x00000040
#define     HDMI_LINK_CTL02_A2H_L0HALF1_SHIFT                  6
#define     HDMI_LINK_CTL02_A2H_L0HALF2_MASK                   0x00000080
#define     HDMI_LINK_CTL02_A2H_L0HALF2_SHIFT                  7

#define HDMI_LINK_CONTROL_03_REG                               (HDMI_BASE + 0x02c)
#define     HDMI_LINK_CTL03_A2H_L0STANDBY_MASK                 0x00000001
#define     HDMI_LINK_CTL03_A2H_L0STANDBY_SHIFT                0
#define      HDMI_LINK_CTL03_A2H_L0STANDBY_STANDBY             (1UL<<0)
#define      HDMI_LINK_CTL03_A2H_L0STANDBY_NORMAL              (0UL<<0)
#define     HDMI_LINK_CTL03_A2H_L0PWRDN_MASK                   0x00000002
#define     HDMI_LINK_CTL03_A2H_L0PWRDN_SHIFT                  1
#define      HDMI_LINK_CTL03_A2H_L0PWRDN_PWRDN                 (1UL<<1)
#define      HDMI_LINK_CTL03_A2H_L0PWRDN_NORMAL                (0UL<<1)
#define     HDMI_LINK_CTL03_A2H_L0SLEEP_MASK                   0x00000004
#define     HDMI_LINK_CTL03_A2H_L0SLEEP_SHIFT                  2
#define      HDMI_LINK_CTL03_A2H_L0SLEEP_SLEEP                 (1UL<<2)
#define      HDMI_LINK_CTL03_A2H_L0SLEEP_NORMAL                (0UL<<2)

#define HDMI_CONFIG_REG                                        (HDMI_BASE + 0x040)
#define     HDMI_CONFIG_HDMI_DVI_N_MASK                        0x00000001
#define     HDMI_CONFIG_HDMI_DVI_N_SHIFT                       0
#define        HDMI_CONFIG_HDMI_ENABLE                         ((1UL)<<0)
#define        HDMI_CONFIG_DVI_ENABLE                          ((0UL)<<0)
#define     HDMI_CONFIG_INFO_RESET_MASK                        0x00000004
#define     HDMI_CONFIG_INFO_RESET_SHIFT                       2
#define     HDMI_CONFIG_SW_RESET_MASK                          0x00000008
#define     HDMI_CONFIG_SW_RESET_SHIFT                         3
#define     HDMI_CONFIG_CRC_LSB_OUT_MASK                       0x00000020
#define     HDMI_CONFIG_CRC_LSB_OUT_SHIFT                      5
#define     HDMI_CONFIG_CRC_LSB_EN_MASK                        0x00000040
#define     HDMI_CONFIG_CRC_LSB_EN_SHIFT                       6
#define     HDMI_CONFIG_HOTPLUG_DIS_MASK                       0x00000080
#define     HDMI_CONFIG_HOTPLUG_DIS_SHIFT                      7

#define HDMI_PACKET_REQUEST_REG                                (HDMI_BASE + 0x048)
#define     HDMI_PACKET_REQ_AV_MUTE_REQ_MASK                   0x00000001
#define     HDMI_PACKET_REQ_AV_MUTE_REQ_SHIFT                  0
#define     HDMI_PACKET_REQ_AV_MUTE_EN_MASK                    0x00000002
#define     HDMI_PACKET_REQ_AV_MUTE_EN_SHIFT                   1
#define     HDMI_PACKET_REQ_NULL_REQ_MASK                      0x00000080
#define     HDMI_PACKET_REQ_NULL_REQ_SHIFT                     7
/* revC feature: auto mode */
#define     HDMI_PACKET_REQ_CTRL_TX_EN_MASK                    0x00000010
#define     HDMI_PACKET_REQ_CTRL_TX_EN_SHIFT                   4
#define        HDMI_PACKET_REQ_CTRL_TX_EN_EVERY_VSYNC          0x00000010
#define        HDMI_PACKET_REQ_CTRL_TX_EN_ONCE                 0x00000000



/* new in Rev B */
#define HDMI_ACR_CONFIG_REG                                    (HDMI_BASE + 0x04C)
#define     HDMI_ACR_CONFIG_MODE_MASK                          0x00000001
#define     HDMI_ACR_CONFIG_MODE_SHIFT                         0
#define        HDMI_ACR_CONFIG_MODE_HOST                       0
#define        HDMI_ACR_CONFIG_MODE_CLOCK                      1
#define     HDMI_ACR_CONFIG_TX_REQ_MASK                        0x00000080
#define     HDMI_ACR_CONFIG_TX_REQ_SHIFT                       7
/* new in rev C */
#define     HDMI_ACR_CONFIG_CTS_0_DIS_MASK                     0x00000008
#define     HDMI_ACR_CONFIG_CTS_0_DIS_SHIFT                    3
#define     HDMI_ACR_CONFIG_CTS_MODE_MASK                      0x00000030
#define     HDMI_ACR_CONFIG_CTS_MODE_SHIFT                     4

#define HDMI_AVI_CONFIG_REG                                    (HDMI_BASE + 0x050)
#define     HDMI_AVI_CONFIG_RATE_MASK                          0x0000000F
#define     HDMI_AVI_CONFIG_RATE_SHIFT                         0
#define     HDMI_AVI_CONFIG_RESET_MASK                         0x00000010
#define     HDMI_AVI_CONFIG_RESET_SHIFT                        4
#define     HDMI_AVI_CONFIG_TX_REQ_MASK                        0x00000040
#define     HDMI_AVI_CONFIG_TX_REQ_SHIFT                       6
#define     HDMI_AVI_CONFIG_TX_EN_MASK                         0x00000080
#define     HDMI_AVI_CONFIG_TX_EN_SHIFT                        7

#define HDMI_AUDIO_INFOFRAME_CONFIG_REG                        (HDMI_BASE + 0x054)
#define     HDMI_AUDIO_INFOFRAME_CONFIG_RATE_MASK              0x0000000F
#define     HDMI_AUDIO_INFOFRAME_CONFIG_RATE_SHIFT             0
#define     HDMI_AUDIO_INFOFRAME_CONFIG_RESET_MASK             0x00000010
#define     HDMI_AUDIO_INFOFRAME_CONFIG_RESET_SHIFT            4
#define     HDMI_AUDIO_INFOFRAME_CONFIG_TX_REQ_MASK            0x00000040
#define     HDMI_AUDIO_INFOFRAME_CONFIG_TX_REQ_SHIFT           6
#define     HDMI_AUDIO_INFOFRAME_CONFIG_TX_EN_MASK             0x00000080
#define     HDMI_AUDIO_INFOFRAME_CONFIG_TX_EN_SHIFT            7

#define HDMI_ACP_CONFIG_REG                                    (HDMI_BASE + 0x058)
#define     HDMI_ACP_CONFIG_RATE_MASK                          0x0000000F
#define     HDMI_ACP_CONFIG_RATE_SHIFT                         0
#define     HDMI_ACP_CONFIG_RESET_MASK                         0x00000010
#define     HDMI_ACP_CONFIG_RESET_SHIFT                        4
#define     HDMI_ACP_CONFIG_MODE_MASK                          0x00000020
#define     HDMI_ACP_CONFIG_MODE_SHIFT                         5
#define        HDMI_ACP_CONFIG_MODE_RATE                       (0UL<<5)
#define        HDMI_ACP_CONFIG_MODE_TIMER                      (1UL<<5)
#define     HDMI_ACP_CONFIG_TX_REQ_MASK                        0x00000040
#define     HDMI_ACP_CONFIG_TX_REQ_SHIFT                       6
#define     HDMI_ACP_CONFIG_TX_EN_MASK                         0x00000080
#define     HDMI_ACP_CONFIG_TX_EN_SHIFT                        7

#define HDMI_GEN_CONFIG_REG                                    (HDMI_BASE + 0x05C)
#define     HDMI_GEN_CONFIG_RATE_MASK                          0x0000000F
#define     HDMI_GEN_CONFIG_RATE_SHIFT                         0
#define     HDMI_GEN_CONFIG_RESET_MASK                         0x00000010
#define     HDMI_GEN_CONFIG_RESET_SHIFT                        4
#define     HDMI_GEN_CONFIG_MODE_MASK                          0x00000020
#define     HDMI_GEN_CONFIG_MODE_SHIFT                         5
#define        HDMI_GEN_CONFIG_MODE_RATE                       (0UL<<5)
#define        HDMI_GEN_CONFIG_MODE_TIMER                      (1UL<<5)
#define     HDMI_GEN_CONFIG_TX_REQ_MASK                        0x00000040
#define     HDMI_GEN_CONFIG_TX_REQ_SHIFT                       6
#define     HDMI_GEN_CONFIG_TX_EN_MASK                         0x00000080
#define     HDMI_GEN_CONFIG_TX_EN_SHIFT                        7

#define HDMI_INFOFRAME_PORT_REG                                (HDMI_BASE + 0x080)
#define     HDMI_INFOFRAME_PORT_MASK                           0x000000ff
#define     HDMI_INFOFRAME_PORT_SHIFT                          0

#define HDMI_AVI_INFOFRAME_PORT_REG                            (HDMI_BASE + 0x084)

#define HDMI_AUDIO_INFOFRAME_PORT_REG                          (HDMI_BASE + 0x088)

#define HDMI_ACP_PORT_REG                                      (HDMI_BASE + 0x08C)

#define HDMI_GEN_PORT_REG                                      (HDMI_BASE + 0x090)

#define HDMI_STATUS_REG                                        (HDMI_BASE + 0x0C0)
#define     HDMI_STATUS_HOTPLUG_MASK                           0x00000002
#define     HDMI_STATUS_HOTPLUG_SHIFT                          1
#define     HDMI_STATUS_MON_SENSE_MASK                         0x00000004
#define     HDMI_STATUS_MON_SENSE_SHIFT                        2
#define     HDMI_STATUS_AV_MUTED_MASK                          0x00000008
#define     HDMI_STATUS_AV_MUTED_SHIFT                         3
#define     HDMI_STATUS_SW_RESET_DONE_MASK                     0x00000080
#define     HDMI_STATUS_SW_RESET_DONE_SHIFT                    7

#define HDMI_AUDIO_STATUS_REG                                  (HDMI_BASE + 0x0C8)
#define     HDMI_AUDIO_STATUS_AUDIO_OCC_MASK                   0x0000000f
#define     HDMI_AUDIO_STATUS_AUDIO_OCC_SHIFT                  0

#define HDMI_PACKET_TX_STATUS_REG                              (HDMI_BASE + 0x0CC)
#define     HDMI_PACKET_TX_STATUS_NULL_TXD_MASK                0x00000001
#define     HDMI_PACKET_TX_STATUS_NULL_TXD_SHIFT               0
#define     HDMI_PACKET_TX_STATUS_CTRL_TXD_MASK                0x00000002
#define     HDMI_PACKET_TX_STATUS_CTRL_TXD_SHIFT               1
#define     HDMI_PACKET_TX_STATUS_PCM_TXD_MASK                 0x00000002
#define     HDMI_PACKET_TX_STATUS_PCM_TXD_SHIFT                1

#define HDMI_INFOFRAME_BUFFER_STATUS_REG                       (HDMI_BASE + 0x0D0)
#define     HDMI_INFOFRAME_BUFFER_STATUS_RCVD_MASK             0x00000001
#define     HDMI_INFOFRAME_BUFFER_STATUS_RCVD_SHIFT            0
#define     HDMI_INFOFRAME_BUFFER_STATUS_TXD_MASK              0x00000002
#define     HDMI_INFOFRAME_BUFFER_STATUS_TXD_SHIFT             1
#define     HDMI_INFOFRAME_BUFFER_STATUS_FULL_MASK             0x00000040
#define     HDMI_INFOFRAME_BUFFER_STATUS_FULL_SHIFT            6
#define     HDMI_INFOFRAME_BUFFER_STATUS_RST_DONE_MASK         0x00000080
#define     HDMI_INFOFRAME_BUFFER_STATUS_RST_DONE_SHIFT        7

#define HDMI_ACR_STATUS_REG                                    (HDMI_BASE + 0x0D4)
#define     HDMI_ACR_STATUS_TXD_MASK                           0x00000002
#define     HDMI_ACR_STATUS_TXD_SHIFT                          1
#define     HDMI_ACR_STATUS_MISSED_MASK                        0x00000004
#define     HDMI_ACR_STATUS_MISSED_SHIFT                       2
#define     HDMI_ACR_STATUS_OFF_MASK                           0x00000008
#define     HDMI_ACR_STATUS_OFF_SHIFT                          3

#define HDMI_AVI_STATUS_REG                                    (HDMI_BASE + 0x0D8)
#define     HDMI_AVI_STATUS_RCVD_MASK                          0x00000001
#define     HDMI_AVI_STATUS_RCVD_SHIFT                         0
#define     HDMI_AVI_STATUS_TXD_MASK                           0x00000002
#define     HDMI_AVI_STATUS_TXD_SHIFT                          1
#define     HDMI_AVI_STATUS_MISSED_MASK                        0x00000004
#define     HDMI_AVI_STATUS_MISSED_SHIFT                       2
#define     HDMI_AVI_STATUS_OFF_MASK                           0x00000008
#define     HDMI_AVI_STATUS_OFF_SHIFT                          3
#define     HDMI_AVI_STATUS_RST_DONE_MASK                      0x00000080
#define     HDMI_AVI_STATUS_RST_DONE_SHIFT                     7

#define HDMI_AUDIO_INFOFRAME_STATUS_REG                        (HDMI_BASE + 0x0DC)
#define     HDMI_AUDIO_INFOFRAME_STATUS_RCVD_MASK              0x00000001
#define     HDMI_AUDIO_INFOFRAME_STATUS_RCVD_SHIFT             0
#define     HDMI_AUDIO_INFOFRAME_STATUS_TXD_MASK               0x00000002
#define     HDMI_AUDIO_INFOFRAME_STATUS_TXD_SHIFT              1
#define     HDMI_AUDIO_INFOFRAME_STATUS_MISSED_MASK            0x00000004
#define     HDMI_AUDIO_INFOFRAME_STATUS_MISSED_SHIFT           2
#define     HDMI_AUDIO_INFOFRAME_STATUS_OFF_MASK               0x00000008
#define     HDMI_AUDIO_INFOFRAME_STATUS_OFF_SHIFT              3
#define     HDMI_AUDIO_INFOFRAME_STATUS_RST_DONE_MASK          0x00000080
#define     HDMI_AUDIO_INFOFRAME_STATUS_RST_DONE_SHIFT         7

#define HDMI_ACP_STATUS_REG                                    (HDMI_BASE + 0x0E0)
#define     HDMI_ACP_STATUS_RCVD_MASK                          0x00000001
#define     HDMI_ACP_STATUS_RCVD_SHIFT                         0
#define     HDMI_ACP_STATUS_TXD_MASK                           0x00000002
#define     HDMI_ACP_STATUS_TXD_SHIFT                          1
#define     HDMI_ACP_STATUS_MISSED_MASK                        0x00000004
#define     HDMI_ACP_STATUS_MISSED_SHIFT                       2
#define     HDMI_ACP_STATUS_OFF_MASK                           0x00000008
#define     HDMI_ACP_STATUS_OFF_SHIFT                          3
#define     HDMI_ACP_STATUS_RST_DONE_MASK                      0x00000080
#define     HDMI_ACP_STATUS_RST_DONE_SHIFT                     7

#define HDMI_GEN_STATUS_REG                                    (HDMI_BASE + 0x0E4)
#define     HDMI_GEN_STATUS_RCVD_MASK                          0x00000001
#define     HDMI_GEN_STATUS_RCVD_SHIFT                         0
#define     HDMI_GEN_STATUS_TXD_MASK                           0x00000002
#define     HDMI_GEN_STATUS_TXD_SHIFT                          1
#define     HDMI_GEN_STATUS_MISSED_MASK                        0x00000004
#define     HDMI_GEN_STATUS_MISSED_SHIFT                       2
#define     HDMI_GEN_STATUS_OFF_MASK                           0x00000008
#define     HDMI_GEN_STATUS_OFF_SHIFT                          3
#define     HDMI_GEN_STATUS_RST_DONE_MASK                      0x00000080
#define     HDMI_GEN_STATUS_RST_DONE_SHIFT                     7

/* x is valid from 0~2 */
#define HDMI_AUDIO_N_REG(x)                                    (HDMI_BASE + 0x100 + (x)*4)
#define     HDMI_AUDIO_N_MASK                                  0x000000ff
#define     HDMI_AUDIO_N_SHIFT                                 0

/* x is valid from 0~2 */
#define HDMI_AUDIO_CTS1_REG(x)                                 (HDMI_BASE + 0x110 + (x)*4)
#define     HDMI_AUDIO_CTS1_MASK                               0x000000ff
#define     HDMI_AUDIO_CTS1_SHIFT                              0

#define HDMI_CRC_SEED_REG                                      (HDMI_BASE + 0x13c)
#define     HDMI_CRC_SEED_MASK                                 0x000000ff
#define     HDMI_CRC_SEED_SHIFT                                0

#define HDMI_REG_MASK                                          0x000000FF

/* x is valid from 0~3 */
#define HDMI_ACP_TIMER_REG(x)                                  (HDMI_BASE + 0x140 + (x)*4)

/* x is valid from 0~3 */
#define HDMI_GEN_TIMER_REG(x)                                  (HDMI_BASE + 0x150 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_AUDIO_PKT_COUNTER_REG(x)                          (HDMI_BASE + 0x180 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_AUDIO_SAMPLE_COUNTER_REG(x)                       (HDMI_BASE + 0x190 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_NULL_PKT_COUNTER_REG(x)                           (HDMI_BASE + 0x1A0 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_CTRL_PKT_COUNTER_REG(x)                           (HDMI_BASE + 0x1B0 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_ACR_PKT_COUNTER_REG(x)                            (HDMI_BASE + 0x1C0 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_INFOFRAME_PKT_COUNTER_REG(x)                      (HDMI_BASE + 0x1D0 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_AVI_PKT_COUNTER_REG(x)                            (HDMI_BASE + 0x1E0 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_AUDIO_INFOFRAME_PKT_COUNTER_REG(x)                (HDMI_BASE + 0x1F0 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_ACP_PKT_COUNTER_REG(x)                            (HDMI_BASE + 0x200 + (x)*4)

/* x is valid from 0~1 */
#define HDMI_GEN_PKT_COUNTER_REG(x)                            (HDMI_BASE + 0x210 + (x)*4)

#define HDMI_CSCONV_SEL_REG                                    (HDMI_BASE + 0x3C0)
#define     HDMI_CSCONV_SEL_MASK                               0x0000000f
#define     HDMI_CSCONV_SEL_SHIFT                              0

#define HDMI_GAIN_GYL_LO_REG                                   (HDMI_BASE + 0x3C4)
#define     HDMI_GAIN_GYL_LO_MASK                              0x000000c0
#define     HDMI_GAIN_GYL_LO_SHIFT                             6

#define HDMI_GAIN_GYL_HI_REG                                   (HDMI_BASE + 0x3C8)
#define     HDMI_GAIN_GYL_HI_MASK                              0x000000ff
#define     HDMI_GAIN_GYL_HI_SHIFT                             0

#define HDMI_GAIN_RPR_LO_REG                                   (HDMI_BASE + 0x3CC)
#define     HDMI_GAIN_RPR_LO_MASK                              0x000000c0
#define     HDMI_GAIN_RPR_LO_SHIFT                             6

#define HDMI_GAIN_RPR_HI_REG                                   (HDMI_BASE + 0x3D0)
#define     HDMI_GAIN_RPR_HI_MASK                              0x000000ff
#define     HDMI_GAIN_RPR_HI_SHIFT                             0

#define HDMI_GAIN_BPB_LO_REG                                   (HDMI_BASE + 0x3D4)
#define     HDMI_GAIN_BPB_LO_MASK                              0x000000c0
#define     HDMI_GAIN_BPB_LO_SHIFT                             6

#define HDMI_GAIN_BPB_HI_REG                                   (HDMI_BASE + 0x3D8)
#define     HDMI_GAIN_BPB_HI_MASK                              0x000000ff
#define     HDMI_GAIN_BPB_HI_SHIFT                             0

#define HDMI_TGEN_CONFIG_REG                                   (HDMI_BASE + 0x3DC)
#define     HDMI_TGEN_CONFIG_VSYNC_POL_IND_MASK                0x00000004
#define     HDMI_TGEN_CONFIG_VSYNC_POL_IND_SHIFT               2
#define     HDMI_TGEN_CONFIG_VSYNC_POL_IND_POS                 (1UL<<2)
#define     HDMI_TGEN_CONFIG_VSYNC_POL_IND_NEG                 (0UL<<2)


#endif
/******************************/
/* RFModulator Boxster Module */
/******************************/
#define CNXT_RFMOD_INTERNAL_NUM_UNITS 1
#define TVM_BASE      0xE05E0000

/* All registers are 8 bits. If no specific masks are defined, */
/* the value is a single 8 bit number                          */
#define TVM_REG_MASK                        0x000000FF
#define TVM_MODULE_ID_REG                       (TVM_BASE + 0x00)
#define TVM_SOFT_RESET_REG                      (TVM_BASE + 0x04)
#define     TVM_SOFT_RESET_MICRO_MASK           0x00000010
#define     TVM_SOFT_RESET_MICRO_SHIFT          4
#define         TVM_SOFT_RESET_MICRO            (1UL<<4)
#define     TVM_SOFT_RESET_SOFT_RESET_MASK      0x00000001
#define     TVM_SOFT_RESET_SOFT_RESET_SHIFT     0
#define         TVM_SOFT_RESET_SOFT_RESET       (1UL<<0)
#define TVM_DAC_PLL_CTRL_REG                    (TVM_BASE + 0x08)
#define     TVM_DAC_PLL_CTRL_PLL_LOCK_MASK      0x0000001
#define     TVM_DAC_PLL_CTRL_PLL_LOCK_SHIFT     0
#define         TVM_DAC_PLL_CTRL_PLL_LOCKED     (1UL<<0)
#define         TVM_DAC_PLL_CTRL_PLL_UNLOCKED   (0UL<<0)
#define     TVM_DAC_PLL_CTRL_PLL_ENABLE_MASK    0x00000002
#define     TVM_DAC_PLL_CTRL_PLL_ENABLE_SHIFT   1
#define         TVM_DAC_PLL_CTRL_PLL_DISABLED   (0UL<<1)
#define         TVM_DAC_PLL_CTRL_PLL_ENABLED    (1UL<<1)
#define     TVM_DAC_PLL_CTRL_POWER_DOWN_MASK    0x00000004
#define     TVM_DAC_PLL_CTRL_POWER_DOWN_SHIFT   2
#define         TVM_DAC_PLL_CTRL_POWER_UP       (0UL<<2)
#define         TVM_DAC_PLL_CTRL_POWER_DOWN     (1UL<<2)
#define     TVM_DAC_PLL_CTRL_RESET_RAND_MASK    0x00000008
#define     TVM_DAC_PLL_CTRL_RESET_RAND_SHIFT   3
#define         TVM_DAC_PLL_CTRL_RESET_RAND     (1UL<<3)
#define     TVM_DAC_PLL_CTRL_RANDOM_MSB_MASK    0x00000010
#define     TVM_DAC_PLL_CTRL_RANDOM_MSB_SHIFT   4
#define         TVM_DAC_PLL_CTRL_NO_RANDOM_MSB  (0UL<<4)
#define         TVM_DAC_PLL_CTRL_RANDOM_MSB     (1UL<<4)
#define     TVM_DAC_PLL_CTRL_PLL_SELECT_MASK    0x00000020
#define     TVM_DAC_PLL_CTRL_PLL_SELECT_SHIFT   5
#define     TVM_DAC_PLL_CTRL_PREDIV_EN_MASK     0x00000040
#define     TVM_DAC_PLL_CTRL_PREDIV_EN_SHIFT    6
#define     TVM_DAC_PLL_CTRL_POSTDIV_MASK       0x00000180
#define     TVM_DAC_PLL_CTRL_POSTDIV_SHIFT      7
#define     TVM_DAC_PLL_CTRL_PLL_XTS_MASK       0x0001F800
#define     TVM_DAC_PLL_CTRL_PLL_XTS_SHIFT      11
#define     TVM_DAC_PLL_CTRL_PLL_NPLUS2_MASK    0x00020000
#define     TVM_DAC_PLL_CTRL_PLL_NPLUS2_SHIFT   17
#define     TVM_DAC_PLL_CTRL_PLL_SPMP_MASK      0x01FC0000
#define     TVM_DAC_PLL_CTRL_PLL_SPMP_SHIFT     18
#define TVM_STEREO_GAIN_REG                     (TVM_BASE + 0x20)
#define     TVM_STEREO_GAIN_MASK                0x00000FFF
#define     TVM_STEREO_GAIN_SHIFT               0
#define TVM_RF_MOD_AUD_SELECT_REG               (TVM_BASE + 0x24)
#define     TVM_RF_MOD_AUD_SELECT_MASK          0x00000001
#define     TVM_RF_MOD_AUD_SELECT_SHIFT         0
#define          TVM_RF_MOD_AUD_SELECT_MONO     (0UL<<0)
#define          TVM_RF_MOD_AUD_SELECT_STEREO   (1UL<<0)
#define TVM_APP_AUD_SELECT_REG                  (TVM_BASE + 0x28)
#define     TVM_APP_AUD_SELECT_MASK             0x00000001
#define     TVM_APP_AUD_SELECT_SHIFT            0
#define          TVM_APP_AUD_SELECT_MONO        (1UL<<0)
#define          TVM_APP_AUD_SELECT_STEREO      (0UL<<0)
#define TVM_MONO_FL3_GAIN_REG                   (TVM_BASE + 0x40)
#define     TVM_MONO_FL3_GAIN_MASK              0x00000007
#define     TVM_MONO_FL3_GAIN_SHIFT             0
#define TVM_MONO_FL3_K_REG                      (TVM_BASE + 0x44)
#define     TVM_MONO_FL3_K_MASK                 0x00000003
#define     TVM_MONO_FL3_K_SHIFT                0
#define TVM_MONO_FL11_BYPASS_REG                (TVM_BASE + 0x48)
#define     TVM_MONO_FL11_BYPASS_MASK           0x00000001
#define     TVM_MONO_FL11_BYPASS_SHIFT          0
#define TVM_MONO_FL11_SAMP_RATE_REG             (TVM_BASE + 0x4C)
#define     TVM_MONO_FL11_SAMP_RATE_MASK        0x00000001
#define     TVM_MONO_FL11_SAMP_RATE_SHIFT       0
#define           TVM_MONO_FL11_SAMP_RATE_48K   (0UL<<0)
#define           TVM_MONO_FL11_SAMP_RATE_44K   (1UL<<0)
#define TVM_MONO_FL1_DDSSTD_AUD_REG             (TVM_BASE + 0x60)
#define     TVM_MONO_FL1_DDSSTD_AUD_MASK        0x000FFFFF
#define     TVM_MONO_FL1_DDSSTD_AUD_SHIFT       0 
#define TVM_MONO_FL2_PD_REG                     (TVM_BASE + 0x70)
#define     TVM_MONO_FL2_PD_MASK                0x00001FFF
#define     TVM_MONO_FL2_PD_SHIFT               0 
#define TVM_MONO_FL2_KD_REG                     (TVM_BASE + 0x74)
#define     TVM_MONO_FL2_KD_MASK                0x00001FFF
#define     TVM_MONO_FL2_KD_SHIFT               0 
#define TVM_STEREO_SUM_FL3_GAIN_REG             (TVM_BASE + 0x80)
#define     TVM_STEREO_SUM_FL3_GAIN_MASK        0x00000007
#define     TVM_STEREO_SUM_FL3_GAIN_SHIFT       0 
#define TVM_STEREO_SUM_FL3_K_REG                (TVM_BASE + 0x84)
#define     TVM_STEREO_SUM_FL3_K_MASK           0x00000003
#define     TVM_STEREO_SUM_FL3_K_SHIFT          0 
#define TVM_STEREO_SUM_FL11_BYPASS_REG          (TVM_BASE + 0x88)
#define     TVM_STEREO_SUM_FL11_BYPASS_MASK     0x00000001
#define     TVM_STEREO_SUM_FL11_BYPASS_SHIFT    0 
#define           TVM_STEREO_SUM_FL11_BYPASS    (1UL<<0)
#define           TVM_STEREO_SUM_FL11_FILTERING (0UL<<0) 
#define TVM_STEREO_SUM_FL11_SAMP_RATE_REG           (TVM_BASE + 0x8C)
#define     TVM_STEREO_SUM_FL11_SAMP_RATE_MASK      0x00000001
#define     TVM_STEREO_SUM_FL11_SAMP_RATE_SHIFT     0
#define           TVM_STEREO_SUM_FL11_SAMP_RATE_48K (0UL<<0)
#define           TVM_STEREO_SUM_FL11_SAMP_RATE_44K (1UL<<0)
#define TVM_STEREO_SUM_FL1_DDSSTD_AUD_REG       (TVM_BASE + 0xA0)
#define     TVM_STEREO_SUM_FL1_DDSSTD_AUD_MASK  0x000FFFFF
#define     TVM_STEREO_SUM_FL1_DDSSTD_AUD_SHIFT 0
#define TVM_STEREO_DIFF_FL3_GAIN_REG            (TVM_BASE + 0xC4)
#define     TVM_STEREO_DIFF_FL3_GAIN_MASK       0x00000007
#define     TVM_STEREO_DIFF_FL3_GAIN_SHIFT      0
#define TVM_STEREO_DIFF_FL3_K_REG               (TVM_BASE + 0xC8)
#define     TVM_STEREO_DIFF_FL3_K_MASK          0x00000003
#define     TVM_STEREO_DIFF_FL3_K_SHIFT         0
#define TVM_STEREO_DIFF_FL11_BYPASS_REG          (TVM_BASE + 0xCC)
#define     TVM_STEREO_DIFF_FL11_BYPASS_MASK     0x00000001
#define     TVM_STEREO_DIFF_FL11_BYPASS_SHIFT    0
#define           TVM_STEREO_DIFF_FL11_BYPASS    (1UL<<0)
#define           TVM_STEREO_DIFF_FL11_FILTERING (0UL<<0) 
#define TVM_STEREO_DIFF_FL11_SAMP_RATE_REG            (TVM_BASE + 0xD0)
#define     TVM_STEREO_DIFF_FL11_SAMP_RATE_MASK       0x00000001
#define     TVM_STEREO_DIFF_FL11_SAMP_RATE_SHIFT      0
#define           TVM_STEREO_DIFF_FL11_SAMP_RATE_48K  (0UL<<0)
#define           TVM_STEREO_DIFF_FL11_SAMP_RATE_44K  (1UL<<0)
#define TVM_STEREO_DIFF_FL1_DDSSTD_AUD_REG       (TVM_BASE + 0xE4)
#define     TVM_STEREO_DIFF_FL1_DDSSTD_AUD_MASK  0x000FFFFF
#define     TVM_STEREO_DIFF_FL1_DDSSTD_AUD_SHIFT 0
#define TVM_SPECTRAL_COMPR_K_BITS_REG            (TVM_BASE + 0xF0)
#define     TVM_SPECTRAL_COMPR_K_BITS_MASK       0x0000000F
#define     TVM_SPECTRAL_COMPR_K_BITS_SHIFT      0

#define TVM_GAIN_ADJ_REG                         (TVM_BASE + 0xF4)
#define     TVM_GAIN_ADJ_MASK                    0x0000FFFF
#define     TVM_GAIN_ADJ_SHIFT                   0

#define TVM_DBX_VAR_PRE_COEF_C_REG               (TVM_BASE + 0x13C)
#define     TVM_DBX_VAR_PRE_COEF_C_MASK          0x00000007
#define     TVM_DBX_VAR_PRE_COEF_C_SHIFT         0

#define TVM_SM2_B0_REG                           (TVM_BASE + 0x168)
#define     TVM_SM2_B0_MASK                      0x00007FFF
#define     TVM_SM2_B0_SHIFT                     0
#define TVM_SM2_B1_REG                           (TVM_BASE + 0x16C)
#define     TVM_SM2_B1_MASK                      0x00007FFF
#define     TVM_SM2_B1_SHIFT                     0
#define TVM_DIGITAL_PLL_FSYNC_WORD_REG           (TVM_BASE + 0x18C)
#define     TVM_DIGITAL_PLL_FSYNC_WORD_MASK      0x0000FFFF
#define     TVM_DIGITAL_PLL_FSYNC_WORD_SHIFT     0
#define TVM_DIGITAL_PLL_F1_LEVEL_REG             (TVM_BASE + 0x190)
#define     TVM_DIGITAL_PLL_F1_LEVEL_MASK        0x00007FFF
#define     TVM_DIGITAL_PLL_F1_LEVEL_SHIFT       0
#define TVM_DIGITAL_PLL_F2_LEVEL_REG             (TVM_BASE + 0x194)
#define     TVM_DIGITAL_PLL_F2_LEVEL_MASK        0x00007FFF
#define     TVM_DIGITAL_PLL_F2_LEVEL_SHIFT       0
#define TVM_DIGITAL_PLL_F1_PHASE_ADJ_REG         (TVM_BASE + 0x198)
#define     TVM_DIGITAL_PLL_F1_PHASE_ADJ_MASK    0x0000FFFF
#define     TVM_DIGITAL_PLL_F1_PHASE_ADJ_SHIFT   0
#define TVM_DIGITAL_PLL_F2_PHASE_ADJ_REG         (TVM_BASE + 0x19C)
#define     TVM_DIGITAL_PLL_F2_PHASE_ADJ_MASK    0x0000FFFF
#define     TVM_DIGITAL_PLL_F2_PHASE_ADJ_SHIFT   0
#define TVM_ELLIP_LPF_MASK                       0x003FFFFF
#define TVM_ELLIP_LPF_SHIFT                      0
#define TVM_ELLIP_LPF_A1_REG                     (TVM_BASE + 0x1A8)
#define TVM_ELLIP_LPF_B1_REG                     (TVM_BASE + 0x1AC)
#define TVM_ELLIP_LPF_C1_REG                     (TVM_BASE + 0x1B0)
#define TVM_ELLIP_LPF_A2_REG                     (TVM_BASE + 0x1B4)
#define TVM_ELLIP_LPF_B2_REG                     (TVM_BASE + 0x1B8)
#define TVM_ELLIP_LPF_C2_REG                     (TVM_BASE + 0x1BC)
#define TVM_ELLIP_LPF_A3_REG                     (TVM_BASE + 0x1C0)
#define TVM_ELLIP_LPF_B3_REG                     (TVM_BASE + 0x1C4)
#define TVM_ELLIP_LPF_C3_REG                     (TVM_BASE + 0x1C8)
#define TVM_ELLIP_LPF_A4_REG                     (TVM_BASE + 0x1CC)
#define TVM_ELLIP_LPF_B4_REG                     (TVM_BASE + 0x1D0)
#define TVM_ELLIP_LPF_C4_REG                     (TVM_BASE + 0x1D4)
#define TVM_ELLIP_LPF_A5_REG                     (TVM_BASE + 0x1D8)
#define TVM_ELLIP_LPF_B5_REG                     (TVM_BASE + 0x1DC)
#define TVM_ELLIP_LPF_C5_REG                     (TVM_BASE + 0x1E0)
#define TVM_ELLIP_LPF_A6_REG                     (TVM_BASE + 0x1E4)
#define TVM_ELLIP_LPF_B6_REG                     (TVM_BASE + 0x1E8)
#define TVM_ELLIP_LPF_C6_REG                     (TVM_BASE + 0x1EC)

#define TVM_RFMOD_FL5_CARRIER_RATIO_REG          (TVM_BASE + 0x200)
#define     TVM_RFMOD_FL5_CARRIER_RATIO_MASK     0x00007FFF
#define     TVM_RFMOD_FL5_CARRIER_RATIO_SHIFT    0
#define TVM_RFMOD_FL5_AUD_DEVIATION_REG          (TVM_BASE + 0x204)
#define     TVM_RFMOD_FL5_AUD_DEVIATION_MASK     0x00000FFF
#define     TVM_RFMOD_FL5_AUD_DEVIATION_SHIFT    0
#define TVM_RFMOD_FL5_OFFSET_FREQ_REG            (TVM_BASE + 0x208)
#define     TVM_RFMOD_FL5_OFFSET_FREQ_MASK       0x000FFFFF
#define     TVM_RFMOD_FL5_OFFSET_FREQ_SHIFT      0
#define TVM_RFMOD_FL7_FREQ_REG                   (TVM_BASE + 0x214)
#define     TVM_RFMOD_FL7_FREQ_MASK              0x000FFFFF
#define     TVM_RFMOD_FL7_FREQ_SHIFT             0
#define TVM_RFMOD_MODULATION_DEPTH_REG           (TVM_BASE + 0x218)
#define     TVM_RFMOD_MODULATION_DEPTH_MASK      0x0000FFFF
#define     TVM_RFMOD_MODULATION_DEPTH_SHIFT     0
#define TVM_RFMOD_SI_REG                         (TVM_BASE + 0x21C)
#define     TVM_RFMOD_SI_MASK                    0x00000001
#define     TVM_RFMOD_SI_SHIFT                   0
#define           TVM_RFMOD_SI_INVERTED          (1UL<<0)
#define           TVM_RFMOD_SI_NORMAL            (0UL<<0)
#define TVM_FL10_DDSTD_VID_REG                   (TVM_BASE + 0x230)
#define     TVM_FL10_DDSTD_VID_MASK              0x000FFFFF
#define     TVM_FL10_DDSTD_VID_SHIFT             0
#define TVM_FL10_INPUT_GAIN_REG                  (TVM_BASE + 0x234)
#define     TVM_FL10_INPUT_GAIN_MASK             0x0000000F
#define     TVM_FL10_INPUT_GAIN_SHIFT            0
#define TVM_FL8_VDAC_GAIN_REG                    (TVM_BASE + 0x240)
#define     TVM_FL8_VDAC_GAIN_MASK               0x000000FF
#define     TVM_FL8_VDAC_GAIN_SHIFT              0
#define TVM_FL8_CH4_SELECT_REG                   (TVM_BASE + 0x244)
#define     TVM_FL8_CH4_SELECT_MASK              0x00000001
#define     TVM_FL8_CH4_SELECT_SHIFT             0
#define           TVM_FL8_CH4_SELECT_CH4         (1UL<<0)
#define           TVM_FL8_CH4_SELECT_CH3         (0UL<<0)
#define TVM_APP_INPUT_GAIN_REG                   (TVM_BASE + 0x250)
#define     TVM_APP_INPUT_GAIN_MASK              0x000FFFFF1
#define     TVM_APP_INPUT_GAIN_SHIFT             0
#define TVM_APP_INTERPOLATION_RATIO_REG          (TVM_BASE + 0x254)
#define     TVM_APP_INTERPOLATION_RATIO_MASK     0x000FFFFF1
#define     TVM_APP_INTERPOLATION_RATIO_SHIFT    0
#define TVM_MAX_HOLD_REG                         (TVM_BASE + 0x268)
#define     TVM_MAX_HOLD_CLR_MASK                0x00000001
#define     TVM_MAX_HOLD_CLR_SHIFT               0
#define     TVM_MAX_HOLD_2C_MASK                 0x00000010
#define     TVM_MAX_HOLD_2C_SHIFT                4
#define            TVM_MAX_HOLD_2C_ENABLE        (1UL<<4)
#define            TVM_MAX_HOLD_2C_DISABLE       (0UL<<4)
#define     TVM_MAX_HOLD_MASK                    0x00000100
#define     TVM_MAX_HOLD_SHIFT                   8
#define            TVM_MAX_HOLD_MAX              (1UL<<8)
#define            TVM_MAX_HOLD_MIN              (0UL<<8)
#define TVM_MAX_HOLD_MODULE_REG                  (TVM_BASE + 0x26C)
#define     TVM_MAX_HOLD_MODULE_MASK             0x0000001F
#define     TVM_MAX_HOLD_MODULE_SHIFT            0
#define TVM_MAX_HOLD_DATA_REG                    (TVM_BASE + 0x270)
#define     TVM_MAX_HOLD_DATA_MASK               0x0000000F
#define     TVM_MAX_HOLD_DATA_SHIFT              0
#define TVM_RFMOD_SERVO_REG                      (TVM_BASE + 0x274)
#define     TVM_RFMOD_SERVO_MASK                 0x0000000F
#define     TVM_RFMOD_SERVO_SHIFT                0
#define TVM_MONO_SERVO_REG                       (TVM_BASE + 0x278)
#define     TVM_MONO_SERVO_MASK                  0x0000000F
#define     TVM_MONO_SERVO_SHIFT                 0
#define TVM_STEREO_SUM_SERVO_REG                 (TVM_BASE + 0x27C)
#define     TVM_STEREO_SUM_SERVO_MASK            0x0000000F
#define     TVM_STEREO_SUM_SERVO_SHIFT           0
#define TVM_STEREO_DIFF_SERVO_REG                (TVM_BASE + 0x280)
#define     TVM_STEREO_DIFF_SERVO_MASK           0x0000000F
#define     TVM_STEREO_DIFF_SERVO_SHIFT          0
#define TVM_APP_RESAMPLER_SERVO_REG              (TVM_BASE + 0x284)
#define     TVM_APP_RESAMPLER_SERVO_MASK         0x0000000F
#define     TVM_APP_RESAMPLER_SERVO_SHIFT        0

/********************************/
/* Graphics Acceleration Module */
/********************************/
/*
******************************************************************************
 *
 *     GXA_PARM_BASE                                         (GXA_BASE + 0x00)
 *     GXA_PARM0_REG                                         (GXA_BASE + 0x00)
 *     GXA_PARM1_REG                                         (GXA_BASE + 0x04)
 *     GXA_PARM2_REG                                         (GXA_BASE + 0x08)
 *     GXA_PARM3_REG                                         (GXA_BASE + 0x0C)
 *     GXA_PARM4_REG                                         (GXA_BASE + 0x10)
 *     GXA_PARM5_REG                                         (GXA_BASE + 0x14)
 *     GXA_PARM6_REG                                         (GXA_BASE + 0x18)
 *     GXA_CMD_REG                                           (GXA_BASE + 0x1C)
 *     GXA_FG_COLOR_REG                                      (GXA_BASE + 0x20)
 *     GXA_BG_COLOR_REG                                      (GXA_BASE + 0x24)
 *     GXA_LINE_PATT_REG                                     (GXA_BASE + 0x28)
 *     GXA_DST_XY_INC_REG                                    (GXA_BASE + 0x2C)
 *     GXA_CFG_REG                                           (GXA_BASE + 0x30)  
 *     GXA_BLT_CONTROL_REG                                   (GXA_BASE + 0x34)
 *     GXA_LINE_CONTROL_REG                                  (GXA_BASE + 0x38)
 *     GXA_BMAP_BASE                                         (GXA_BASE + 0x40)
 *     GXA_BMAP0_TYPE_REG                                    (GXA_BASE + 0x40)
 *     GXA_BMAP0_ADDR_REG                                    (GXA_BASE + 0x44)
 *     GXA_BMAP1_TYPE_REG                                    (GXA_BASE + 0x48)
 *     GXA_BMAP1_ADDR_REG                                    (GXA_BASE + 0x4C)
 *     GXA_BMAP2_TYPE_REG                                    (GXA_BASE + 0x50)
 *     GXA_BMAP2_ADDR_REG                                    (GXA_BASE + 0x54)
 *     GXA_BMAP3_TYPE_REG                                    (GXA_BASE + 0x58)
 *     GXA_BMAP3_ADDR_REG                                    (GXA_BASE + 0x5C)
 *     GXA_BMAP4_TYPE_REG                                    (GXA_BASE + 0x60)
 *     GXA_BMAP4_ADDR_REG                                    (GXA_BASE + 0x64)
 *     GXA_BMAP5_TYPE_REG                                    (GXA_BASE + 0x68)
 *     GXA_BMAP5_ADDR_REG                                    (GXA_BASE + 0x6C)
 *     GXA_BMAP6_TYPE_REG                                    (GXA_BASE + 0x70)
 *     GXA_BMAP6_ADDR_REG                                    (GXA_BASE + 0x74)
 *     GXA_BMAP7_TYPE_REG                                    (GXA_BASE + 0x78)
 *     GXA_BMAP7_ADDR_REG                                    (GXA_BASE + 0x7C)
 *     GXA_BRES0_ADDR_REG                                    (GXA_BASE + 0x80)
 *     GXA_BRES0_ERR_REG                                     (GXA_BASE + 0x84)
 *     GXA_BRES0_K1_REG                                      (GXA_BASE + 0x88)
 *     GXA_BRES0_K2_REG                                      (GXA_BASE + 0x8C)
 *     GXA_BRES0_INC1_REG                                    (GXA_BASE + 0x90)
 *     GXA_BRES0_INC2_REG                                    (GXA_BASE + 0x94)
 *     GXA_BRES0_LENGTH_REG                                  (GXA_BASE + 0x98)
 *     GXA_DEPTH_REG                                         (GXA_BASE + 0xF4)
 *     GXA_CFG2_REG                                          (GXA_BASE + 0xFC)
 *     GXA_BMAP0_AUX_ADDR_REG                                (GXA_BASE + 0x0100)
 *     GXA_BMAP1_AUX_ADDR_REG                                (GXA_BASE + 0x0104)
 *     GXA_BMAP2_AUX_ADDR_REG                                (GXA_BASE + 0x0108)
 *     GXA_BMAP3_AUX_ADDR_REG                                (GXA_BASE + 0x010C)
 *     GXA_BMAP4_AUX_ADDR_REG                                (GXA_BASE + 0x0110)
 *     GXA_BMAP5_AUX_ADDR_REG                                (GXA_BASE + 0x0114)
 *     GXA_BMAP6_AUX_ADDR_REG                                (GXA_BASE + 0x0118)
 *     GXA_BMAP7_AUX_ADDR_REG                                (GXA_BASE + 0x011C)
 *     GXA_SC_NORMALIZER_REG                                 (GXA_BASE + 0x0120)
 *     GXA_CSC_CF_SET0_REG                                   (GXA_BASE + 0x0124)
 *     GXA_CSC_CF_SET1_REG                                   (GXA_BASE + 0x0128)
 *     GXA_CSC_CF_SET2_REG                                   (GXA_BASE + 0x012C)
 *
 *****************************************************************************
 */
#define GXA_BASE  (ASX2_BASE + 0)

/* gui registers and commands */
#define GXA_PARM_BASE                                         (GXA_BASE + 0x00)
#define GXA_PARM0_REG                                         (GXA_BASE + 0x00)
#define GXA_PARM1_REG                                         (GXA_BASE + 0x04)
#define GXA_PARM2_REG                                         (GXA_BASE + 0x08)
#define GXA_PARM3_REG                                         (GXA_BASE + 0x0C)
#define GXA_PARM4_REG                                         (GXA_BASE + 0x10)
#define GXA_PARM5_REG                                         (GXA_BASE + 0x14)
#define GXA_PARM6_REG                                         (GXA_BASE + 0x18)

#define GXA_CMD_REG                                           (GXA_BASE + 0x1C)
#define     GXA_CMD_PARM_COUNT_MASK                               0x0000001C
#define     GXA_CMD_PARM_COUNT_SHIFT                                     2
#define     GXA_CMD_DST_BMAP_MASK                                 0x000000E0
#define     GXA_CMD_DST_BMAP_SHIFT                                       5
#define     GXA_CMD_SRC_BMAP_MASK                                 0x00000700
#define     GXA_CMD_SRC_BMAP_SHIFT                                       8
#define     GXA_CMD_CMD_NUM_MASK                                  0x0003F800
#define     GXA_CMD_CMD_NUM_SHIFT                                       11
#define     GXA_CMD_STATE_MASK                                    0x00700000
#define     GXA_CMD_STATE_SHIFT                                         20
#define     GXA_CMD_WAIT4_VERT_MASK                               0x00800000
#define     GXA_CMD_WAIT4_VERT_SHIFT                                    23
#define     GXA_CMD_QMARK_VAL_MASK                                0xFF000000
#define     GXA_CMD_QMARK_VAL_SHIFT                                     24
#define GXA_FG_COLOR_REG                                      (GXA_BASE + 0x20)
#define GXA_BG_COLOR_REG                                      (GXA_BASE + 0x24)
#define GXA_LINE_PATT_REG                                     (GXA_BASE + 0x28)
#define GXA_DST_XY_INC_REG                                    (GXA_BASE + 0x2C)
#define     GXA_DST_X_INC_VAL_MASK                                0x00000FFF
#define     GXA_DST_X_INC_VAL_SHIFT                                      0
#define     GXA_DST_X_SIGN_EXT_MASK                               0x0000F000
#define     GXA_DST_X_SIGN_EXT_SHIFT                                    12
#define     GXA_DST_Y_INC_VAL_MASK                                0x0FFF0000
#define     GXA_DST_Y_INC_VAL_SHIFT                                     16
#define     GXA_DST_Y_SIGN_EXT_MASK                               0xF0000000
#define     GXA_DST_Y_SIGN_EXT_SHIFT                                    28
#define GXA_CFG_REG                                           (GXA_BASE + 0x30)  
#define     GXA_CFG_ROP_MASK                                      0x0000001F
#define     GXA_CFG_ROP_SHIFT                                            0
#define     GXA_CFG_MONO_FLIP_EN_MASK                             0x00000100
#define     GXA_CFG_MONO_FLIP_EN_SHIFT                                   8
#define     GXA_CFG_SRC_TRANSPARENCY_MASK                         0x00003000
#define     GXA_CFG_SRC_TRANSPARENCY_SHIFT                              12
#define     GXA_CFG_ALPHA_TRANSPARENCY_MASK                       0x00004000
#define     GXA_CFG_ALPHA_TRANSPARENCY_SHIFT                            14
#define     GXA_CFG_PRESERVE_ALPHA_MASK                           0x00080000
#define     GXA_CFG_PRESERVE_ALPHA_SHIFT                                19
#define     GXA_CFG_ALPHA_BLEND_SEL_MASK                          0x00300000
#define     GXA_CFG_ALPHA_BLEND_SEL_SHIFT                               20
#define     GXA_CFG_ALPHA_INSIDE_OUT_MASK                         0x01000000
#define     GXA_CFG_ALPHA_INSIDE_OUT_SHIFT                              24
#define     GXA_CFG_CMP_LINE_CNT_EN_MASK                          0x02000000
#define     GXA_CFG_CMP_LINE_CNT_EN_SHIFT                               25
#define     GXA_CFG_FORCE_PAT_RELOAD_MASK                         0x08000000
#define     GXA_CFG_FORCE_PAT_RELOAD_SHIFT                              27
#define     GXA_CFG_DITHERING_DISABLE_MASK                        0x20000000
#define     GXA_CFG_DITHERING_DISABLE_SHIFT                             29
#define GXA_BLT_CONTROL_REG                                   (GXA_BASE + 0x34)
#define     GXA_BLT_DIR_MASK                                      0x00000001
#define     GXA_BLT_DIR_SHIFT                                            0
#define     GXA_BLT_SCAN_LINE_CNT_MASK                            0x0FFF0000
#define     GXA_BLT_SCAN_LINE_CNT_SHIFT                                 16
#define GXA_LINE_CONTROL_REG                                  (GXA_BASE + 0x38)
#define     GXA_LINE_NT_REVERSIBLE_MASK                           0x00000001
#define     GXA_LINE_NT_REVERSIBLE_SHIFT                                 0
#define     GXA_LINE_INVERT_ON_ZERO_MASK                          0x00000002
#define     GXA_LINE_INVERT_ON_ZERO_SHIFT                                1
#define     GXA_LINE_SKIP_LAST_MASK                               0x00000004
#define     GXA_LINE_SKIP_LAST_SHIFT                                     2
#define     GXA_LINE_SKIP_FIRST_MASK                              0x00000008
#define     GXA_LINE_SKIP_FIRST_SHIFT                                    3
#define     GXA_LINE_CALC_ONLY_MASK                               0x00000010
#define     GXA_LINE_CALC_ONLY_SHIFT                                     4
#define     GXA_LINE_X_REVERSIBLE_MASK                            0x00000020
#define     GXA_LINE_X_REVERSIBLE_SHIFT                                  5
#define     GXA_LINE_SIGN_DY_MASK                                 0x00000100
#define     GXA_LINE_SIGN_DY_SHIFT                                       8
#define     GXA_LINE_SIGN_DX_MASK                                 0x00000200
#define     GXA_LINE_SIGN_DX_SHIFT                                       9
#define     GXA_LINE_XMAJOR_MASK                                  0x00000400
#define     GXA_LINE_XMAJOR_SHIFT                                       10
#define GXA_BMAP_BASE                                         (GXA_BASE + 0x40)
#define GXA_BMAP0_TYPE_REG                                    (GXA_BASE + 0x40)
#define GXA_BMAP0_ADDR_REG                                    (GXA_BASE + 0x44)
#define GXA_BMAP1_TYPE_REG                                    (GXA_BASE + 0x48)
#define GXA_BMAP1_ADDR_REG                                    (GXA_BASE + 0x4C)
#define GXA_BMAP2_TYPE_REG                                    (GXA_BASE + 0x50)
#define GXA_BMAP2_ADDR_REG                                    (GXA_BASE + 0x54)
#define GXA_BMAP3_TYPE_REG                                    (GXA_BASE + 0x58)
#define GXA_BMAP3_ADDR_REG                                    (GXA_BASE + 0x5C)
#define GXA_BMAP4_TYPE_REG                                    (GXA_BASE + 0x60)
#define GXA_BMAP4_ADDR_REG                                    (GXA_BASE + 0x64)
#define GXA_BMAP5_TYPE_REG                                    (GXA_BASE + 0x68)
#define GXA_BMAP5_ADDR_REG                                    (GXA_BASE + 0x6C)
#define GXA_BMAP6_TYPE_REG                                    (GXA_BASE + 0x70)
#define GXA_BMAP6_ADDR_REG                                    (GXA_BASE + 0x74)
#define GXA_BMAP7_TYPE_REG                                    (GXA_BASE + 0x78)
#define     GXA_BMAP_TYPE_PITCH_MASK                              0x00003FFF
#define     GXA_BMAP_TYPE_PITCH_SHIFT                                    0
#define     GXA_BMAP_TYPE_PIXEL_FMT_EXT_MASK                      0x00008000
#define     GXA_BMAP_TYPE_PIXEL_FMT_EXT_SHIFT                           15
#define     GXA_BMAP_TYPE_PIXEL_FMT_MASK                          0x001F0000
#define     GXA_BMAP_TYPE_PIXEL_FMT_SHIFT                               16
#define     GXA_BMAP_TYPE_NOT_SATURATED_C_COMP_MASK               0x00200000
#define     GXA_BMAP_TYPE_NOT_SATURATED_C_COMP_SHIFT                    21
#define     GXA_BMAP_TYPE_NOT_SATURATED_Y_COMP_MASK               0x00400000
#define     GXA_BMAP_TYPE_NOT_SATURATED_Y_COMP_SHIFT                    22
#define     GXA_BMAP_TYPE_COLOR_INFO_YCC_PIXEL_FMT_MASK           0x00800000
#define     GXA_BMAP_TYPE_COLOR_INFO_YCC_PIXEL_FMT_SHIFT                23
#define     GXA_BMAP_TYPE_MONO_MASK                               0x01000000
#define     GXA_BMAP_TYPE_MONO_SHIFT                                    24
#define     GXA_BMAP_TYPE_VIDEO_MASK                              0x02000000
#define     GXA_BMAP_TYPE_VIDEO_SHIFT                                   25
#define     GXA_BMAP_TYPE_PATTERN_MASK                            0x04000000
#define     GXA_BMAP_TYPE_PATTERN_SHIFT                                 26
#define     GXA_BMAP_TYPE_SOLID_FILL_MASK                         0x08000000
#define     GXA_BMAP_TYPE_SOLID_FILL_SHIFT                              27
#define     GXA_BMAP_TYPE_PATTERN_SZ_MASK                         0x30000000
#define     GXA_BMAP_TYPE_PATTERN_SZ_SHIFT                              28
#define GXA_BMAP7_ADDR_REG                                    (GXA_BASE + 0x7C)
#define     GXA_BMAP_ADDR_MASK                                    0x3FFFFFFF
#define     GXA_BMAP_ADDR_SHIFT                                          0
#define GXA_BRES0_ADDR_REG                                    (GXA_BASE + 0x80)
#define     GXA_BRES0_ADDR_MASK                                   0x7FFFFFFF
#define     GXA_BRES0_ADDR_SHIFT                                         0
#define GXA_BRES0_ERR_REG                                     (GXA_BASE + 0x84)
#define GXA_BRES0_K1_REG                                      (GXA_BASE + 0x88)
#define GXA_BRES0_K2_REG                                      (GXA_BASE + 0x8C)
#define GXA_BRES0_INC1_REG                                    (GXA_BASE + 0x90)
#define GXA_BRES0_INC2_REG                                    (GXA_BASE + 0x94)
#define     GXA_BRES0_INC_INCREMENT_MASK                          0x0003FFF8
#define     GXA_BRES0_INC_INCREMENT_SHIFT                                3
#define     GXA_BRES0_INC_SIGN_EXTEND_MASK                        0xFFFC0000
#define     GXA_BRES0_INC_SIGN_EXTEND_SHIFT                             18
#define GXA_BRES0_LENGTH_REG                                  (GXA_BASE + 0x98)
#define     GXA_BRES0_LENGTH_MASK                                 0x00000FFF
#define     GXA_BRES0_LENGTH_SHIFT                                       0
#define GXA_DEPTH_REG                                         (GXA_BASE + 0xF4)
#define     GXA_DEPTH_CMD_Q_NON_EMPTY_MASK                        0x00010000
#define     GXA_DEPTH_CMD_Q_NON_EMPTY_SHIFT                             16
#define     GXA_DEPTH_GFE_PIPE_BUSY_MASK                          0x00020000
#define     GXA_DEPTH_GFE_PIPE_BUSY_SHIFT                               17
#define     GXA_DEPTH_RSLT_Q_NON_EMPTY_MASK                       0x00040000
#define     GXA_DEPTH_RSLT_Q_NON_EMPTY_SHIFT                            18
#define     GXA_DEPTH_GBE_PIPE_BUSY_MASK                          0x00020000
#define     GXA_DEPTH_GBE_PIPE_BUSY_SHIFT                               17
#define     GXA_DEPTH_CMD_Q_WAIT4_VERT_MASK                       0x01000000
#define     GXA_DEPTH_CMD_Q_WAIT4_VERT_SHIFT                            24
#define     GXA_DEPTH_CMD_Q_DEPTH_MASK                            0x7E000000
#define     GXA_DEPTH_CMD_Q_DEPTH_SHIFT                                 25
#define GXA_CFG2_REG                                          (GXA_BASE + 0xFC)
#define     GXA_CFG2_FIXED_ALPHA_MASK                             0x000000ff
#define     GXA_CFG2_FIXED_ALPHA_SHIFT                                   0
#define     GXA_CFG2_START_ON_RFF_BUSY_MASK                       0x00000100
#define     GXA_CFG2_START_ON_RFF_BUSY_SHIFT                             8
#define     GXA_CFG2_SYC_MASTER_SEL_MASK                          0x00000200
#define     GXA_CFG2_SYC_MASTER_SEL_SHIFT                                9
#define     GXA_CFG2_IRQ_EN_HSXERR_MASK                           0x00010000
#define     GXA_CFG2_IRQ_EN_HSXERR_SHIFT                                16
#define     GXA_CFG2_IRQ_EN_QMARK_MASK                            0x00020000
#define     GXA_CFG2_IRQ_EN_QMARK_SHIFT                                 17
#define     GXA_CFG2_IRQ_STAT_HSXERR_MASK                         0x00100000
#define     GXA_CFG2_IRQ_STAT_HSXERR_SHIFT                              20
#define     GXA_CFG2_IRQ_STAT_QMARK_MASK                          0x00200000
#define     GXA_CFG2_IRQ_STAT_QMARK_SHIFT                               21
#define GXA_BMAP0_AUX_ADDR_REG                                (GXA_BASE + 0x100)
#define     GXA_BMAP0_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP0_AUX_ADDR_SHIFT                                     0
#define GXA_BMAP1_AUX_ADDR_REG                                (GXA_BASE + 0x104)
#define     GXA_BMAP1_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP1_AUX_ADDR_SHIFT                                     0
#define GXA_BMAP2_AUX_ADDR_REG                                (GXA_BASE + 0x108)
#define     GXA_BMAP2_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP2_AUX_ADDR_SHIFT                                     0
#define GXA_BMAP3_AUX_ADDR_REG                                (GXA_BASE + 0x10C)
#define     GXA_BMAP3_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP3_AUX_ADDR_SHIFT                                     0
#define GXA_BMAP4_AUX_ADDR_REG                                (GXA_BASE + 0x110)
#define     GXA_BMAP4_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP4_AUX_ADDR_SHIFT                                     0
#define GXA_BMAP5_AUX_ADDR_REG                                (GXA_BASE + 0x114)
#define     GXA_BMAP5_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP5_AUX_ADDR_SHIFT                                     0
#define GXA_BMAP6_AUX_ADDR_REG                                (GXA_BASE + 0x118)
#define     GXA_BMAP6_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP6_AUX_ADDR_SHIFT                                     0
#define GXA_BMAP7_AUX_ADDR_REG                                (GXA_BASE + 0x11C)
#define     GXA_BMAP7_AUX_ADDR_MASK                               0x3FFFFFFF
#define     GXA_BMAP7_AUX_ADDR_SHIFT                                     0
#define GXA_SC_NORMALIZER_REG                                 (GXA_BASE + 0x120)
#define     GXA_SC_NORMALIZER_SC_CTRL_MASK                        0x00000003
#define     GXA_SC_NORMALIZER_SC_CTRL_SHIFT                              0
#define     GXA_SC_NORMALIZER_NORMALIZER_FACT_MASK                0x00000700
#define     GXA_SC_NORMALIZER_NORMALIZER_FACT_SHIFT                      8
#define GXA_CSC_CF_SET0_REG                                   (GXA_BASE + 0x124)
#define     GXA_CSC_CF_SET0_CFX2_MASK                             0x000007FF
#define     GXA_CSC_CF_SET0_CFX2_SHIFT                                   0
#define     GXA_CSC_CF_SET0_CFX1_MASK                             0x003FF800
#define     GXA_CSC_CF_SET0_CFX1_SHIFT                                  11
#define     GXA_CSC_CF_SET0_CFX0_MASK                             0xFFC00000
#define     GXA_CSC_CF_SET0_CFX0_SHIFT                                  22
#define GXA_CSC_CF_SET1_REG                                   (GXA_BASE + 0x128)
#define     GXA_CSC_CF_SET1_CFX2_MASK                             0x000007FF
#define     GXA_CSC_CF_SET1_CFX2_SHIFT                                   0
#define     GXA_CSC_CF_SET1_CFX1_MASK                             0x003FF800
#define     GXA_CSC_CF_SET1_CFX1_SHIFT                                  11
#define     GXA_CSC_CF_SET1_CFX0_MASK                             0xFFC00000
#define     GXA_CSC_CF_SET1_CFX0_SHIFT                                  22
#define GXA_CSC_CF_SET2_REG                                   (GXA_BASE + 0x12C)
#define     GXA_CSC_CF_SET2_CFX2_MASK                             0x000007FF
#define     GXA_CSC_CF_SET2_CFX2_SHIFT                                   0
#define     GXA_CSC_CF_SET2_CFX1_MASK                             0x003FF800
#define     GXA_CSC_CF_SET2_CFX1_SHIFT                                  11
#define     GXA_CSC_CF_SET2_CFX0_MASK                             0xFFC00000
#define     GXA_CSC_CF_SET2_CFX0_SHIFT                                  22

#define GXA_GQ_ENTRIES     32          /* Dword entries in graphics queue */
#define GXA_NON_QUEUED     0x00000000l /* nonqueued register offset */

/* max. gxa unit for trinity */
#define CNXT_GRAPHICS_MAX_UNITS 1

/***************************/
/*  32 BIT ACCESS VALUES   */
/***************************/

/* GXA Fifo Depth Register */
#define GUI_BUSY           0x00080000l
#define RESULT_FIFO_BUSY   0x00040000l
#define GUI_QUEUE_BUSY     0x00020000l
#define GUI_FIFO_NON_EMPTY 0x00010000l

#define GUI_GQUE_DEPTH     0x7e000000l

/* Bitmap Context registers fields */
#define BM_TYPE_MASK   0x3F000000l
#define BM_PITCH_MASK  0x00003fffl

#define BM_FORMAT_MASK 0x001f0000l
#define BM_ADDR_MASK   0x3fffffffl

/* GXA Configuration Register */
#define ROP_FIELD             0x0000000Fl
#define MONO_FLIP             0x00000100l
#define TRANSP_ENABLE         0x00001000l
#define ENABLE_SCAN_COUNT     0x02000000l
#define PRESERVE_ALPHA        0x00080000l
#define FORCE_PAT_RELOAD      0x08000000l
#define INSIDE_OUT_ALPHA      0x01000000l
#define ALPHA_STORE_DST       0x00000000l
#define ALPHA_STORE_SRC       0x00400000l
#define ALPHA_STORE_FIXED     0x00800000l
#define USE_DST_ALPHA         0x00000000l
#define USE_SRC_ALPHA         0x00100000l
#define USE_FIXED_ALPHA       0x00200000l
#define USE_ALPHA_IN_TRANSP   0x00004000l


/* GXA Config2 32 bit access */
#define GXA_STAT_QMARK        0x00200000l
#define GXA_STAT_HSXERR       0x00100000l
#define GXA_EN_QMARK_IRQ      0x00020000l
#define GXA_EN_HSXERR_IRQ     0x00010000l
#define GXA_EN_RFF_BUSY       0x00000100l

/* GXA Blit Control Register */
#define BLT_BACKWARDS        1

/* GXA Line Control Register */
#define NT_REVERSIBLE        1
#define SKIP_LAST            4
#define CALC_ONLY            0x10
#define DY_NEGATIVE          0x100
#define DX_NEGATIVE          0x200
#define XMAJOR               0x400

/* GXA Scale Factor Format */
#define GXA_SCALE_FRAC_MASK   0x0000FFFF
#define GXA_SCALE_FRAC_SHIFT  0
#define GXA_SCALE_INT_MASK    0x00FF0000
#define GXA_SCALE_INT_SHIFT   16

/* GXA Destination Patch X Extents Format */
#define GXA_DEST_PAT_X_EXT_FRAC_MASK   0x0000FFFF
#define GXA_DEST_PAT_X_EXT_PRAC_SHIFT  0
#define GXA_DEST_PAT_X_EXT_INT_MASK    0x0FFF0000
#define GXA_DEST_PAT_X_EXT_INT_SHIFT   16                  

/* GXA max. Source Patch X Extents in pixels */
#define GXA_MAX_SRC_PAT_X_EXT          24

/*************************/
/* Pulse Width Modulator */
/*************************/

/*******************************************************************************
 *
 *     PWM_IRQR_REG                                    (PWM_BASE + 0x00000000)
 *     PWM_CONTROL_REG                                 (PWM_BASE + 0x00000004)
 *     PWM_PULSE_REG                                   (PWM_BASE + 0x00000008)
 *     PWM_STATUS_REG                                  (PWM_BASE + 0x0000000C)
 *
 ******************************************************************************/
#define PWM_BASE  0xE0480000

#define PWM_IRQR_REG                                   (PWM_BASE + 0x00000000)
#define PWM_CONTROL_REG                                (PWM_BASE + 0x00000004)
#define     PWM_CONTROL_ENABLE_MASK                        0x00000001
#define     PWM_CONTROL_ENABLE_SHIFT                              0
#define     PWM_CONTROL_IDLE_HIGH_MASK                     0x00000002
#define     PWM_CONTROL_IDLE_HIGH_SHIFT                           1
#define     PWM_CONTROL_CONT_MASK                          0x00000004
#define     PWM_CONTROL_CONT_SHIFT                                2
#define     PWM_CONTROL_ENBL_RDY_INT_MASK                  0x00000008
#define     PWM_CONTROL_ENBL_RDY_INT_SHIFT                        3
#define     PWM_CONTROL_ENBL_DONE_INT_MASK                 0x00000010
#define     PWM_CONTROL_ENBL_DONE_INT_SHIFT                       4
#define     PWM_CONTROL_RELOAD_MASK                        0x00000020
#define     PWM_CONTROL_RELOAD_SHIFT                              5
#define     PWM_CONTROL_PRESCALE_MASK                      0x00000700
#define     PWM_CONTROL_PRESCALE_SHIFT                            8
#define PWM_PULSE_REG                                  (PWM_BASE + 0x00000008)
#define     PWM_PULSE_FIRST_MASK                           0xFFFF0000
#define     PWM_PULSE_FIRST_SHIFT                                 16
#define     PWM_PULSE_SECOND_MASK                          0x0000FFFF
#define     PWM_PULSE_SECOND_SHIFT                                0
#define PWM_STATUS_REG                                 (PWM_BASE + 0x0000000C)

#define PWM_READY_MASK 0x01
#define PWM_DONE_MASK  0x02

#define PWM_NUM_READY(x) (PWM_READY_MASK << ((x) * 2))
#define PWM_NUM_DONE(x)  (PWM_DONE_MASK << ((x) * 2))

/*********************/
/* Tempest subsystem */
/*********************/
#define TEMPEST_BASE            0xE4000000

#define TEMPEST_COMMON_MAP      (TEMPEST_BASE + 0x000000)
#define    TSS_BASE               (TEMPEST_COMMON_MAP + 0xA000)
#define    STC_1W_BASE            (TEMPEST_COMMON_MAP + 0xB000)
#define    STC_4W_BASE            (TEMPEST_COMMON_MAP + 0xB800)
#define    MPEG_SHARED_RAM_1W     (TEMPEST_COMMON_MAP + 0xC000)
#define    MPEG_SHARED_RAM_2W     (TEMPEST_COMMON_MAP + 0xD000)
#define    MPEG_SHARED_RAM_3W     (TEMPEST_COMMON_MAP + 0xE000)
#define    MPEG_SHARED_RAM_4W     (TEMPEST_COMMON_MAP + 0xF000)
#define    MSR_BASE               MPEG_SHARED_RAM_1W
#define    MSR_SIZE               0x800

#define TEMPEST_MVP_MAP        (TEMPEST_BASE + 0x020000)
#define    MVP_RAM                (TEMPEST_MVP_MAP + 0x0000)
#define    MVP_SHARED_RAM         (TEMPEST_MVP_MAP + 0x7000)

#define TEMPEST_IPP_MAP        (TEMPEST_BASE + 0x030000)
#define    IPP_RAM                (TEMPEST_IPP_MAP + 0x0000)
#define    IPP_SHARED_RAM         (TEMPEST_IPP_MAP + 0x7000)

/***********************************************/
/* Transport Stream Switch (TSS) definitions   */
/***********************************************/

/* base addresses of the NIM, HSDP, and TSP register sets in TSS */
#define TSS_NIM_BASE        (TSS_BASE + 0x0000)
#define TSS_HSDP_BASE       (TSS_BASE + 0x0100)
#define TSS_TSP_BASE        (TSS_BASE + 0x0200)

/* size and quantity of TSS NIM, HSDP, and TSP register banks */
#define TSS_NIM_BANK_SIZE   0x20
#define TSS_NIM_NUM_BANKS   4
#define TSS_HSDP_BANK_SIZE  0x20
#define TSS_HSDP_NUM_BANKS  4
#define TSS_TSP_BANK_SIZE   0x20
#define TSS_TSP_NUM_BANKS   4

/* transport stream switch (TSS) NIM register definitions */

/* base address of each kind of TSS NIM register */
#define TSS_NIM_PORT_CTRL_BASE      (TSS_NIM_BASE + 0x00)
#define TSS_NIM_PACKET_CTRL_BASE    (TSS_NIM_BASE + 0x04)
#define TSS_NIM_CLOCK_CTRL_BASE     (TSS_NIM_BASE + 0x0C)
#define TSS_NIM_PORT_STS_BASE       (TSS_NIM_BASE + 0x10)
#define TSS_NIM_INTR_ENA_BASE       (TSS_NIM_BASE + 0x14)

/* definition of the TSS NIM port control register (multiple banks) */
#define TSS_NIM_PORT_CTRL_REG(x)                (TSS_NIM_PORT_CTRL_BASE   + ((x) * TSS_NIM_BANK_SIZE))
#define     TSS_NIM_PORT_ENABLE_MASK            0x00000001
#define     TSS_NIM_PORT_ENABLE_SHIFT           0
#define         TSS_NIM_PORT_ENABLE             (1UL<<0)
#define         TSS_NIM_PORT_DISABLE            (0UL<<0)
#define     TSS_NIM_PORT_DIRECTION_MASK         0x00000002
#define     TSS_NIM_PORT_DIRECTION_SHIFT        1
#define         TSS_NIM_PORT_DIRECTION_INPUT    (0UL<<1)
#define         TSS_NIM_PORT_DIRECTION_INVALID  (1UL<<1)
#define     TSS_NIM_CLOCK_DIRECTION_MASK        0x00000004
#define     TSS_NIM_CLOCK_DIRECTION_SHIFT       2
#define         TSS_NIM_CLOCK_DIRECTION_INPUT   (0UL<<2)
#define         TSS_NIM_CLOCK_DIRECTION_OUTPUT  (1UL<<2)
#define     TSS_NIM_CLOCK_POLARITY_MASK         0x00000008
#define     TSS_NIM_CLOCK_POLARITY_SHIFT        3
#define         TSS_NIM_CLOCK_POLARITY_RISING   (0UL<<3)
#define         TSS_NIM_CLOCK_POLARITY_FALLING  (1UL<<3)
#define     TSS_NIM_CLOCK_SOURCE_MASK           0x00000030
#define     TSS_NIM_CLOCK_SOURCE_SHIFT          4
#define         TSS_NIM_CLOCK_SOURCE_INPUT      (0UL<<4)
#define         TSS_NIM_CLOCK_SOURCE_GEN        (1UL<<4)
#define         TSS_NIM_CLOCK_SOURCE_HSSCLK0    (2UL<<4)
#define         TSS_NIM_CLOCK_SOURCE_HSSCLK1    (3UL<<4)
#define     TSS_NIM_SYNC_POLARITY_MASK          0x00000100
#define     TSS_NIM_SYNC_POLARITY_SHIFT         8
#define        TSS_NIM_SYNC_POLARITY_HIGH       (0UL<<8)
#define        TSS_NIM_SYNC_POLARITY_LOW        (1UL<<8)
#define     TSS_NIM_SYNC_SOURCE_MASK            0x00000C00
#define     TSS_NIM_SYNC_SOURCE_SHIFT           10
#define         TSS_NIM_SYNC_SOURCE_SYNCLEAD    (0UL<<10)
#define         TSS_NIM_SYNC_SOURCE_SYNCLEVEL   (1UL<<10)
#define         TSS_NIM_SYNC_SOURCE_DVLEAD      (2UL<<10)
#define         TSS_NIM_SYNC_SOURCE_SYNCDVLEV   (3UL<<10)
#define     TSS_NIM_DATAVALID_POLARITY_MASK     0x00001000
#define     TSS_NIM_DATAVALID_POLARITY_SHIFT    12
#define         TSS_NIM_DATAVALID_POLARITY_HIGH (0UL<<12)
#define         TSS_NIM_DATAVALID_POLARITY_LOW  (1UL<<12)
#define     TSS_NIM_DATAVALID_WIDTH_MASK        0x00002000
#define     TSS_NIM_DATAVALID_WIDTH_SHIFT       13
#define         TSS_NIM_DATAVALID_WIDTH_FIRST   (0UL<<13)
#define         TSS_NIM_DATAVALID_WIDTH_EVERY   (1UL<<13)
#define     TSS_NIM_DATAVALID_FUNC_MASK         0x0000C000
#define     TSS_NIM_DATAVALID_FUNC_SHIFT        14
#define         TSS_NIM_DATAVALID_FUNC_DATAVALID (0UL<<14)
#define     TSS_NIM_ERRFAIL_POLARITY_MASK       0x00010000
#define     TSS_NIM_ERRFAIL_POLARITY_SHIFT      16
#define         TSS_NIM_ERRFAIL_POLARITY_HIGH   (0UL<<16)
#define         TSS_NIM_ERRFAIL_POLARITY_LOW    (1UL<<16)
#define     TSS_NIM_ERRFAIL_PASSTHRU_MASK       0x00020000
#define     TSS_NIM_ERRFAIL_PASSTRHU_SHIFT      17
#define         TSS_NIM_ERRFAIL_PASSTHRU_SYNC   (0UL<<17)
#define         TSS_NIM_ERRFAIL_PASSTHRU_PASS   (1UL<<17)
#define     TSS_NIM_ERRFAIL_FUNC_MASK           0x000C0000
#define     TSS_NIM_ERRFAIL_FUNC_SHIFT          18
#define         TSS_NIM_ERRFAIL_FUNC_ERRFAIL    (0UL<<18)
#define     TSS_NIM_SER_CONVERSION_MASK         0x00400000
#define     TSS_NIM_SER_CONVERSION_SHIFT        22
#define         TSS_NIM_SER_CONVERSION_PAR      (0UL<<22)
#define         TSS_NIM_SER_CONVERSION_SER2PAR  (1UL<<22)

/* definition of the TSS NIM packet control register (multiple banks) */
#define TSS_NIM_PACKET_CTRL_REG(x)  (TSS_NIM_PACKET_CTRL_BASE + ((x) * TSS_NIM_BANK_SIZE))
#define     TSS_NIM_PACKET_LENGTH_MASK          0x000000FF
#define     TSS_NIM_PACKET_LENGTH_SHIFT         0
#define     TSS_NIM_PACKET_SYNCBYTE_MASK        0x00FF0000
#define     TSS_NIM_PACKET_SYNCBYTE_SHIFT       16
#define     TSS_NIM_PACKET_DSSMODE_MASK         0x01000000
#define     TSS_NIM_PACKET_DSSMODE_SHIFT        24
#define         TSS_NIM_PACKET_DSSMODE_MPEG     (0UL<<24)
#define         TSS_NIM_PACKET_DSSMODE_DSS      (1UL<<24)
#define     TSS_NIM_PACKET_SPLICE_MASK          0x04000000
#define     TSS_NIM_PACKET_SPLICE_SHIFT         26
#define         TSS_NIM_PACKET_SPLICE_NO        (0UL<<26)
#define         TSS_NIM_PACKET_SPLICE_YES       (1UL<<26)

/* definition of the TSS NIM clock control register (multiple banks) */
#define TSS_NIM_CLOCK_CTRL_REG(x)   (TSS_NIM_CLOCK_CTRL_BASE  + ((x) * TSS_NIM_BANK_SIZE))
#define     TSS_NIM_CLOCK_HIGHCOUNT_MASK        0x000000FF
#define     TSS_NIM_CLOCK_HIGHCOUNT_SHIFT       0
#define     TSS_NIM_CLOCK_TOTALCOUNT_MASK       0x0000FF00
#define     TSS_NIM_CLOCK_TOTALCOUNT_SHIFT      8
#define     TSS_NIM_CLOCK_DELAY_MASK            0x00070000
#define     TSS_NIM_CLOCK_DELAY_SHIFT           16
#define     TSS_NIM_CLOCK_DELAYENABLE_MASK      0x00080000
#define     TSS_NIM_CLOCK_DELAYENABLE_SHIFT     19
#define         TSS_NIM_CLOCK_DELAY_ENABLE      (1UL<<19)
#define         TSS_NIM_CLOCK_DELAY_DISABLE     (0UL<<19)
#define     TSS_NIM_CLOCK_ADVANCE_MASK          0x00100000
#define     TSS_NIM_CLOCK_ADVANCE_SHIFT         20
#define         TSS_NIM_CLOCK_ADVANCE_ENABLE    (1UL<<20)
#define         TSS_NIM_CLOCK_ADVANCE_DISABLE   (0UL<<20)

/* definition of the TSS NIM port status register (multiple banks) */
#define TSS_NIM_PORT_STS_REG(x)     (TSS_NIM_PORT_STS_BASE    + ((x) * TSS_NIM_BANK_SIZE))
#define     TSS_NIM_PORT_STATUS_INSYNC_MASK     0x00000001
#define     TSS_NIM_PORT_STATUS_INSYNC_SHIFT    0
#define     TSS_NIM_PORT_STATUS_SYNCLOST_MASK   0x00000002
#define     TSS_NIM_PORT_STATUS_SYNCLOST_SHIFT  1
#define     TSS_NIM_PORT_STATUS_ERRFAIL_MASK    0x00000004
#define     TSS_NIM_PORT_STATUS_ERRFAIL_SHIFT   2
#define     TSS_NIM_PORT_STATUS_SPLICEDONE_MASK 0x00000008
#define     TSS_NIM_PORT_STATUS_SPLICEDONE_SHIFT 3

/* definition of the TSS NIM interrupt enable register (multiple banks) */
#define TSS_NIM_INTR_ENA_REG(x)     (TSS_NIM_INTR_ENA_BASE    + ((x) * TSS_NIM_BANK_SIZE))
#define     TSS_NIM_INTR_ENA_INSYNC_MASK        0x00000001
#define     TSS_NIM_INTR_ENA_INSYNC_SHIFT       0
#define     TSS_NIM_INTR_ENA_SYNCLOST_MASK      0x00000002
#define     TSS_NIM_INTR_ENA_SYNCLOST_SHIFT     1
#define     TSS_NIM_INTR_ENA_ERRFAIL_MASK       0x00000004
#define     TSS_NIM_INTR_ENA_ERRFAIL_SHIFT      2
#define     TSS_NIM_INTR_ENA_SPLICEDONE_MASK    0x00000008
#define     TSS_NIM_INTR_ENA_SPLICEDONE_SHIFT   3

/* transport stream switch (TSS) HSDP register definitions */

/* base address of each kind of TSS HSDP register */
#define TSS_HSDP_PORT_CTRL_BASE         (TSS_HSDP_BASE + 0x00)
#define TSS_HSDP_PACKET_CTRL_BASE       (TSS_HSDP_BASE + 0x04)
#define TSS_HSDP_MUX_CTRL_BASE          (TSS_HSDP_BASE + 0x08)
#define TSS_HSDP_CLOCK_CTRL_BASE        (TSS_HSDP_BASE + 0x0C)
#define TSS_HSDP_PORT_STS_BASE          (TSS_HSDP_BASE + 0x10)
#define TSS_HSDP_INTR_ENA_BASE          (TSS_HSDP_BASE + 0x14)
#define TSS_HSDP_FIFO_STATUS_BASE       (TSS_HSDP_BASE + 0x18)

/* definition of the TSS HSDP port control register (multiple banks) */
#define TSS_HSDP_PORT_CTRL_REG(x)               (TSS_HSDP_PORT_CTRL_BASE   + ((x) * TSS_HSDP_BANK_SIZE))
#define     TSS_HSDP_PORT_ENABLE_MASK           0x00000001
#define     TSS_HSDP_PORT_ENABLE_SHIFT          0
#define         TSS_HSDP_PORT_ENABLE            (1UL<<0)
#define         TSS_HSDP_PORT_DISABLE           (0UL<<0)
#define     TSS_HSDP_PORT_DIRECTION_MASK        0x00000002
#define     TSS_HSDP_PORT_DIRECTION_SHIFT       1
#define         TSS_HSDP_PORT_DIRECTION_INPUT   (0UL<<1)
#define         TSS_HSDP_PORT_DIRECTION_OUTPUT  (1UL<<1)
#define     TSS_HSDP_CLOCK_DIRECTION_MASK       0x00000004
#define     TSS_HSDP_CLOCK_DIRECTION_SHIFT      2
#define         TSS_HSDP_CLOCK_DIRECTION_INPUT  (0UL<<2)
#define         TSS_HSDP_CLOCK_DIRECTION_OUTPUT (1UL<<2)
#define     TSS_HSDP_CLOCK_POLARITY_MASK        0x00000008
#define     TSS_HSDP_CLOCK_POLARITY_SHIFT       3
#define         TSS_HSDP_CLOCK_POLARITY_RISING  (0UL<<3)
#define         TSS_HSDP_CLOCK_POLARITY_FALLING (1UL<<3)
#define     TSS_HSDP_CLOCK_SOURCE_MASK          0x00000070
#define     TSS_HSDP_CLOCK_SOURCE_SHIFT         4
#define         TSS_HSDP_CLOCK_SOURCE_INPUT     (0UL<<4)
#define         TSS_HSDP_CLOCK_SOURCE_GEN       (1UL<<4)
#define         TSS_HSDP_CLOCK_SOURCE_HSSCLK0   (2UL<<4)
#define         TSS_HSDP_CLOCK_SOURCE_HSSCLK1   (3UL<<4)
#define         TSS_HSDP_CLOCK_SOURCE_PAR       (4UL<<4)
#define         TSS_HSDP_CLOCK_SOURCE_PAR8      (5UL<<4)
#define         TSS_HSDP_CLOCK_SOURCE_INCLK     (6UL<<4)
#define         TSS_HSDP_CLOCK_SOURCE_INCLK8    (7UL<<4)
#define     TSS_HSDP_CLOCK_GAP_MASK             0x00000080
#define     TSS_HSDP_CLOCK_GAP_SHIFT            7
#define         TSS_HSDP_CLOCK_GAP_DATAVALID    (0UL<<7)
#define         TSS_HSDP_CLOCK_GAP_CLOCK        (1UL<<7)
#define     TSS_HSDP_SYNC_POLARITY_MASK         0x00000100
#define     TSS_HSDP_SYNC_POLARITY_SHIFT        8
#define         TSS_HSDP_SYNC_POLARITY_HIGH     (0UL<<8)
#define         TSS_HSDP_SYNC_POLARITY_LOW      (1UL<<8)
#define     TSS_HSDP_SYNC_WIDTH_MASK            0x00000200
#define     TSS_HSDP_SYNC_WIDTH_SHIFT           9
#define         TSS_HSDP_SYNC_WIDTH_BIT         (0UL<<9)
#define         TSS_HSDP_SYNC_WIDTH_BYTE        (1UL<<9)
#define     TSS_HSDP_SYNC_SOURCE_MASK           0x00000C00
#define     TSS_HSDP_SYNC_SOURCE_SHIFT          10
#define         TSS_HSDP_SYNC_SOURCE_SYNCLEAD   (0UL<<10)
#define         TSS_HSDP_SYNC_SOURCE_SYNCLEVEL  (1UL<<10)
#define         TSS_HSDP_SYNC_SOURCE_DVLEAD     (2UL<<10)
#define         TSS_HSDP_SYNC_SOURCE_SYNCDVLEV  (3UL<<10)
#define     TSS_HSDP_DATAVALID_POLARITY_MASK    0x00001000
#define     TSS_HSDP_DATAVALID_POLARITY_SHIFT   12
#define         TSS_HSDP_DATAVALID_POLARITY_HIGH (0UL<<12)
#define         TSS_HSDP_DATAVALID_POLARITY_LOW (1UL<<12)
#define     TSS_HSDP_DATAVALID_WIDTH_MASK       0x00002000
#define     TSS_HSDP_DATAVALID_WIDTH_SHIFT      13
#define         TSS_HSDP_DATAVALID_WIDTH_FIRST  (0UL<<13)
#define         TSS_HSDP_DATAVALID_WIDTH_EVERY  (1UL<<13)
#define     TSS_HSDP_DATAVALID_FUNC_MASK        0x0000C000
#define     TSS_HSDP_DATAVALID_FUNC_SHIFT       14
#define         TSS_HSDP_DATAVALID_FUNC_DATAVALID (0UL<<14)
#define         TSS_HSDP_DATAVALID_FUNC_DATAENA (1UL<<14)
#define         TSS_HSDP_DATAVALID_FUNC_DEASSERT (2UL<<14)
#define         TSS_HSDP_DATAVALID_FUNC_ASSERT  (3UL<<14)
#define     TSS_HSDP_ERRFAIL_POLARITY_MASK      0x00010000
#define     TSS_HSDP_ERRFAIL_POLARITY_SHIFT     16
#define         TSS_HSDP_ERRFAIL_POLARITY_HIGH  (0UL<<16)
#define         TSS_HSDP_ERRFAIL_POLARITY_LOW   (1UL<<16)
#define     TSS_HSDP_ERRFAIL_PASSTHRU_MASK      0x00020000
#define     TSS_HSDP_ERRFAIL_PASSTRHU_SHIFT     17
#define         TSS_HSDP_ERRFAIL_PASSTHRU_SYNC  (0UL<<17)
#define         TSS_HSDP_ERRFAIL_PASSTHRU_PASS  (1UL<<17)
#define     TSS_HSDP_ERRFAIL_FUNC_MASK          0x000C0000
#define     TSS_HSDP_ERRFAIL_FUNC_SHIFT         18
#define         TSS_HSDP_ERRFAIL_FUNC_ERRFAIL   (0UL<<18)
#define         TSS_HSDP_ERRFAIL_FUNC_DATA      (1UL<<18)
#define         TSS_HSDP_ERRFAIL_FUNC_DEASSERT  (2UL<<18)
#define         TSS_HSDP_ERRFAIL_FUNC_ASSERT    (3UL<<18)
#define     TSS_HSDP_ERRFAIL_WIDTH_MASK         0x00300000
#define     TSS_HSDP_ERRFAIL_WIDTH_SHIFT        20
#define         TSS_HSDP_ERRFAIL_WIDTH_BYTE     (0UL<<20)
#define         TSS_HSDP_ERRFAIL_WIDTH_BIT      (1UL<<20)
#define         TSS_HSDP_ERRFAIL_WIDTH_PACKET   (2UL<<20)
#define     TSS_HSDP_SER_CONVERSION_MASK        0x00400000
#define     TSS_HSDP_SER_CONVERSION_SHIFT       22
#define         TSS_HSDP_SER_CONVERSION_PAR     (0UL<<22)
#define         TSS_HSDP_SER_CONVERSION_SER2PAR (1UL<<22)
#define     TSS_HSDP_RW_POLARITY_MASK           0x00800000
#define     TSS_HSDP_RW_POLARITY_SHIFT          23
#define         TSS_HSDP_RW_POLARITY_HIGH       (0UL<<23)
#define         TSS_HSDP_RW_POLARITY_LOW        (1UL<<23)

/* definition of the TSS HSDP packet control register (multiple banks) */
#define TSS_HSDP_PACKET_CTRL_REG(x)  (TSS_HSDP_PACKET_CTRL_BASE + ((x) * TSS_HSDP_BANK_SIZE))
#define     TSS_HSDP_PACKET_LENGTH_MASK         0x000000FF
#define     TSS_HSDP_PACKET_LENGTH_SHIFT        0
#define     TSS_HSDP_PACKET_THRESHOLD_MASK      0x0000FF00
#define     TSS_HSDP_PACKET_THRESHOLD_SHIFT     8
#define     TSS_HSDP_PACKET_SYNCBYTE_MASK       0x00FF0000
#define     TSS_HSDP_PACKET_SYNCBYTE_SHIFT      16
#define     TSS_HSDP_PACKET_DSSMODE_MASK        0x01000000
#define     TSS_HSDP_PACKET_DSSMODE_SHIFT       24
#define         TSS_HSDP_PACKET_DSSMODE_MPEG    (0UL<<24)
#define         TSS_HSDP_PACKET_DSSMODE_DSS     (1UL<<24)
#define     TSS_HSDP_PACKET_MODE_MASK           0x02000000
#define     TSS_HSDP_PACKET_MODE_SHIFT          25
#define         TSS_HSDP_PACKET_THRESHOLD_DIS   (0UL<<25)
#define         TSS_HSDP_PACKET_THRESHOLD_ENA   (1UL<<25)
#define     TSS_HSDP_PACKET_SPLICE_MASK         0x04000000
#define     TSS_HSDP_PACKET_SPLICE_SHIFT        26
#define         TSS_HSDP_PACKET_SPLICE_NO       (0UL<<26)
#define         TSS_HSDP_PACKET_SPLICE_YES      (1UL<<26)
#define     TSS_HSDP_PACKET_GAP_MASK            0x08000000
#define     TSS_HSDP_PACKET_GAP_SHIFT           27
#define         TSS_HSDP_PACKET_GAP_NONE        (0UL<<27)
#define         TSS_HSDP_PACKET_GAP_INSERT      (1UL<<27)

/* definition of the TSS HSDP mux control register (multiple banks) */
#define TSS_HSDP_MUX_CTRL_REG(x)    (TSS_HSDP_MUX_CTRL_BASE + ((x) * TSS_HSDP_BANK_SIZE))
#define     TSS_HSDP_MUX_DATA_GROUP_MASK        0x00000003
#define     TSS_HSDP_MUX_DATA_GROUP_SHIFT       0
#define         TSS_HSDP_MUX_DATA_GROUP_NIM     (0UL<<0)
#define         TSS_HSDP_MUX_DATA_GROUP_HSDP    (1UL<<0)
#define         TSS_HSDP_MUX_DATA_GROUP_TSP     (2UL<<0)
#define     TSS_HSDP_MUX_CLOCK_GROUP_MASK       0x0000000C
#define     TSS_HSDP_MUX_CLOCK_GROUP_SHIFT      2
#define         TSS_HSDP_MUX_CLOCK_GROUP_NIM    (0UL<<0)
#define         TSS_HSDP_MUX_CLOCK_GROUP_HSDP   (1UL<<0)
#define         TSS_HSDP_MUX_CLOCK_GROUP_TSP    (2UL<<0)
#define     TSS_HSDP_MUX_DATA_SOURCE_MASK       0x000000F0
#define     TSS_HSDP_MUX_DATA_SOURCE_SHIFT      4
#define     TSS_HSDP_MUX_CLOCK_SOURCE_MASK      0x00000F00
#define     TSS_HSDP_MUX_CLOCK_SOURCE_SHIFT     8

/* definition of the TSS HSDP clock control register (multiple banks) */
#define TSS_HSDP_CLOCK_CTRL_REG(x)   (TSS_HSDP_CLOCK_CTRL_BASE  + ((x) * TSS_HSDP_BANK_SIZE))
#define     TSS_HSDP_CLOCK_HIGHCOUNT_MASK       0x000000FF
#define     TSS_HSDP_CLOCK_HIGHCOUNT_SHIFT      0
#define     TSS_HSDP_CLOCK_TOTALCOUNT_MASK      0x0000FF00
#define     TSS_HSDP_CLOCK_TOTALCOUNT_SHIFT     8
#define     TSS_HSDP_CLOCK_DELAY_MASK           0x00070000
#define     TSS_HSDP_CLOCK_DELAY_SHIFT          16
#define     TSS_HSDP_CLOCK_DELAYENABLE_MASK     0x00080000
#define     TSS_HSDP_CLOCK_DELAYENABLE_SHIFT    19
#define         TSS_HSDP_CLOCK_DELAY_ENABLE     (1UL<<19)
#define         TSS_HSDP_CLOCK_DELAY_DISABLE    (0UL<<19)
#define     TSS_HSDP_CLOCK_ADVANCE_MASK         0x00100000
#define     TSS_HSDP_CLOCK_ADVANCE_SHIFT        20
#define         TSS_HSDP_CLOCK_ADVANCE_ENABLE   (1UL<<20)
#define         TSS_HSDP_CLOCK_ADVANCE_DISABLE  (0UL<<20)

/* definition of the TSS HSDP port status register (multiple banks) */
#define TSS_HSDP_PORT_STS_REG(x)     (TSS_HSDP_PORT_STS_BASE    + ((x) * TSS_HSDP_BANK_SIZE))
#define     TSS_HSDP_PORT_STATUS_INSYNC_MASK    0x00000001
#define     TSS_HSDP_PORT_STATUS_INSYNC_SHIFT   0
#define     TSS_HSDP_PORT_STATUS_SYNCLOST_MASK  0x00000002
#define     TSS_HSDP_PORT_STATUS_SYNCLOST_SHIFT 1
#define     TSS_HSDP_PORT_STATUS_ERRFAIL_MASK   0x00000004
#define     TSS_HSDP_PORT_STATUS_ERRFAIL_SHIFT  2
#define     TSS_HSDP_PORT_STATUS_SPLICEDONE_MASK 0x00000008
#define     TSS_HSDP_PORT_STATUS_SPLICEDONE_SHIFT 3
#define     TSS_HSDP_PORT_STATUS_FIFO_OVERRUN_MASK  0x00000010
#define     TSS_HSDP_PORT_STATUS_FIFO_OVERRUN_SHIFT 4
#define     TSS_HSDP_PORT_STATUS_FIFO_UNDERRUN_MASK 0x00000020
#define     TSS_HSDP_PORT_STATUS_FIFO_UNDERRUN_SHIFT 5

/* definition of the TSS HSDP interrupt enable register (multiple banks) */
#define TSS_HSDP_INTR_ENA_REG(x)     (TSS_HSDP_INTR_ENA_BASE    + ((x) * TSS_HSDP_BANK_SIZE))
#define     TSS_HSDP_INTR_ENA_INSYNC_MASK       0x00000001
#define     TSS_HSDP_INTR_ENA_INSYNC_SHIFT      0
#define     TSS_HSDP_INTR_ENA_SYNCLOST_MASK     0x00000002
#define     TSS_HSDP_INTR_ENA_SYNCLOST_SHIFT    1
#define     TSS_HSDP_INTR_ENA_ERRFAIL_MASK      0x00000004
#define     TSS_HSDP_INTR_ENA_ERRFAIL_SHIFT     2
#define     TSS_HSDP_INTR_ENA_SPLICEDONE_MASK   0x00000008
#define     TSS_HSDP_INTR_ENA_SPLICEDONE_SHIFT  3
#define     TSS_HSDP_INTR_ENA_FIFO_OVERRUN_MASK 0x00000010
#define     TSS_HSDP_INTR_ENA_FIFO_OVERRUN_SHIFT 4
#define     TSS_HSDP_INTR_ENA_FIFO_UNDERRUN_MASK 0x00000020
#define     TSS_HSDP_INTR_ENA_FIFO_UNDERRUN_SHIFT 5

/* definition of the TSS HSDP FIFO status register (multiple banks) */
#define TSS_HSDP_FIFO_STATUS_REG(x)     (TSS_HSDP_FIFO_STATUS_BASE + ((x) * TSS_HSDP_BANK_SIZE))
#define     TSS_HSDP_FIFO_BYTES_FREE_MASK       0x0000FFFF
#define     TSS_HSDP_FIFO_BYTES_FREE_SHIFT      0

/* transport stream switch (TSS) TSP register definitions */

/* base address of each kind of TSS TSP register */
#define TSS_TSP_PORT_CTRL_BASE         (TSS_TSP_BASE + 0x00)
#define TSS_TSP_PACKET_CTRL_BASE       (TSS_TSP_BASE + 0x04)
#define TSS_TSP_MUX_CTRL_BASE          (TSS_TSP_BASE + 0x08)
#define TSS_TSP_PORT_STS_BASE          (TSS_TSP_BASE + 0x10)
#define TSS_TSP_INTR_ENA_BASE          (TSS_TSP_BASE + 0x14)

/* definition of the TSS TSP port control register (multiple banks) */
#define TSS_TSP_PORT_CTRL_REG(x)                (TSS_TSP_PORT_CTRL_BASE   + ((x) * TSS_TSP_BANK_SIZE))
#define     TSS_TSP_PORT_ENABLE_MASK            0x00000001
#define     TSS_TSP_PORT_ENABLE_SHIFT           0
#define         TSS_TSP_PORT_ENABLE             (1UL<<0)
#define         TSS_TSP_PORT_DISABLE            (0UL<<0)
#define     TSS_TSP_SYNC_SOURCE_MASK            0x00000C00
#define     TSS_TSP_SYNC_SOURCE_SHIFT           10
#define         TSS_TSP_SYNC_SOURCE_SYNCLEAD    (0UL<<10)
#define         TSS_TSP_SYNC_SOURCE_SYNCLEVEL   (1UL<<10)
#define         TSS_TSP_SYNC_SOURCE_SYNCDATA    (2UL<<10)
#define     TSS_TSP_ERRFAIL_PASSTHRU_MASK       0x00020000
#define     TSS_TSP_ERRFAIL_PASSTRHU_SHIFT      17
#define         TSS_TSP_ERRFAIL_PASSTHRU_SYNC   (0UL<<17)
#define         TSS_TSP_ERRFAIL_PASSTHRU_PASS   (1UL<<17)
#define     TSS_TSP_ERRFAIL_FUNC_MASK           0x000C0000
#define     TSS_TSP_ERRFAIL_FUNC_SHIFT          18
#define         TSS_TSP_ERRFAIL_FUNC_ERRFAIL    (0UL<<18)
#define         TSS_TSP_ERRFAIL_FUNC_DEASSERT   (2UL<<18)
#define         TSS_TSP_ERRFAIL_FUNC_ASSERT     (3UL<<18)
#define     TSS_TSP_ERRFAIL_WIDTH_MASK          0x00300000
#define     TSS_TSP_ERRFAIL_WIDTH_SHIFT         20
#define         TSS_TSP_ERRFAIL_WIDTH_BYTE      (0UL<<20)
#define         TSS_TSP_ERRFAIL_WIDTH_PACKET    (2UL<<20)

/* definition of the TSS TSP packet control register (multiple banks) */
#define TSS_TSP_PACKET_CTRL_REG(x)      (TSS_TSP_PACKET_CTRL_BASE + ((x) * TSS_TSP_BANK_SIZE))
#define     TSS_TSP_PACKET_LENGTH_MASK          0x000000FF
#define     TSS_TSP_PACKET_LENGTH_SHIFT         0
#define     TSS_TSP_PACKET_SYNCBYTE_MASK        0x00FF0000
#define     TSS_TSP_PACKET_SYNCBYTE_SHIFT       16
#define     TSS_TSP_PACKET_DSSMODE_MASK         0x01000000
#define     TSS_TSP_PACKET_DSSMODE_SHIFT        24
#define         TSS_TSP_PACKET_DSSMODE_MPEG     (0UL<<24)
#define         TSS_TSP_PACKET_DSSMODE_DSS      (1UL<<24)

/* definition of the TSS TSP mux control register (multiple banks) */
#define TSS_TSP_MUX_CTRL_REG(x)         (TSS_TSP_MUX_CTRL_BASE + ((x) * TSS_TSP_BANK_SIZE))
#define     TSS_TSP_MUX_DATA_GROUP_MASK         0x00000003
#define     TSS_TSP_MUX_DATA_GROUP_SHIFT        0
#define         TSS_TSP_MUX_DATA_GROUP_NIM      (0UL<<0)
#define         TSS_TSP_MUX_DATA_GROUP_HSDP     (1UL<<0)
#define         TSS_TSP_MUX_DATA_GROUP_TSP      (2UL<<0)
#define     TSS_TSP_MUX_DATA_SOURCE_MASK        0x000000F0
#define     TSS_TSP_MUX_DATA_SOURCE_SHIFT       4

/* definition of the TSS TSP port status register (multiple banks) */
#define TSS_TSP_PORT_STS_REG(x)     (TSS_TSP_PORT_STS_BASE    + ((x) * TSS_TSP_BANK_SIZE))
#define     TSS_TSP_PORT_STATUS_INSYNC_MASK     0x00000001
#define     TSS_TSP_PORT_STATUS_INSYNC_SHIFT    0
#define     TSS_TSP_PORT_STATUS_SYNCLOST_MASK   0x00000002
#define     TSS_TSP_PORT_STATUS_SYNCLOST_SHIFT  1
#define     TSS_TSP_PORT_STATUS_ERRFAIL_MASK    0x00000004
#define     TSS_TSP_PORT_STATUS_ERRFAIL_SHIFT   2

/* definition of the TSS TSP interrupt enable register (multiple banks) */
#define TSS_TSP_INTR_ENA_REG(x)     (TSS_TSP_INTR_ENA_BASE    + ((x) * TSS_TSP_BANK_SIZE))
#define     TSS_TSP_INTR_ENA_INSYNC_MASK        0x00000001
#define     TSS_TSP_INTR_ENA_INSYNC_SHIFT       0
#define     TSS_TSP_INTR_ENA_SYNCLOST_MASK      0x00000002
#define     TSS_TSP_INTR_ENA_SYNCLOST_SHIFT     1
#define     TSS_TSP_INTR_ENA_ERRFAIL_MASK       0x00000004
#define     TSS_TSP_INTR_ENA_ERRFAIL_SHIFT      2

/* definition of the TSS interrupt status register (one instance) */
#define TSS_INTR_STATUS_REG                     (TSS_BASE + 0x0300)
#define     TSS_INTR_STATUS_NIM_MASK            0x0000000F
#define     TSS_INTR_STATUS_NIM_SHIFT           0
#define     TSS_INTR_STATUS_NIM0_MASK           0x00000001
#define     TSS_INTR_STATUS_NIM0_SHIFT          0
#define     TSS_INTR_STATUS_NIM1_MASK           0x00000002
#define     TSS_INTR_STATUS_NIM1_SHIFT          1
#define     TSS_INTR_STATUS_NIM2_MASK           0x00000004
#define     TSS_INTR_STATUS_NIM2_SHIFT          2
#define     TSS_INTR_STATUS_NIM3_MASK           0x00000008
#define     TSS_INTR_STATUS_NIM3_SHIFT          3
#define     TSS_INTR_STATUS_HSDP_MASK           0x00000F00
#define     TSS_INTR_STATUS_HSDP_SHIFT          8
#define     TSS_INTR_STATUS_HSDP0_MASK          0x00000100
#define     TSS_INTR_STATUS_HSDP0_SHIFT         8
#define     TSS_INTR_STATUS_HSDP1_MASK          0x00000200
#define     TSS_INTR_STATUS_HSDP1_SHIFT         9
#define     TSS_INTR_STATUS_HSDP2_MASK          0x00000400
#define     TSS_INTR_STATUS_HSDP2_SHIFT         10
#define     TSS_INTR_STATUS_HSDP3_MASK          0x00000800
#define     TSS_INTR_STATUS_HSDP3_SHIFT         11
#define     TSS_INTR_STATUS_TSP_MASK            0x000F0000
#define     TSS_INTR_STATUS_TSP_SHIFT           16
#define     TSS_INTR_STATUS_TSP0_MASK           0x00010000
#define     TSS_INTR_STATUS_TSP0_SHIFT          16
#define     TSS_INTR_STATUS_TSP1_MASK           0x00020000
#define     TSS_INTR_STATUS_TSP1_SHIFT          17
#define     TSS_INTR_STATUS_TSP2_MASK           0x00040000
#define     TSS_INTR_STATUS_TSP2_SHIFT          18
#define     TSS_INTR_STATUS_TSP3_MASK           0x00080000
#define     TSS_INTR_STATUS_TSP3_SHIFT          19

/* definition of the TSS interrupt status register (one instance) */
#define TSS_REMAP_REG                           (TSS_BASE + 0x0304)
#define     TSS_REMAP_0_MASK                    0x00000001
#define     TSS_REMAP_0_SHIFT                   0
#define     TSS_REMAP_1_MASK                    0x00000002
#define     TSS_REMAP_1_SHIFT                   1
#define     TSS_REMAP_2_MASK                    0x00000004
#define     TSS_REMAP_2_SHIFT                   2
#define     TSS_REMAP_3_MASK                    0x00000008
#define     TSS_REMAP_3_SHIFT                   3
#define     TSS_REMAP_HS8_ENABLE_MASK           0x00000010
#define     TSS_REMAP_HS8_ENABLE_SHIFT          4
#define     TSS_REMAP_HS8_SELECT_MASK           0x000000E0
#define     TSS_REMAP_HS8_SELECT_SHIFT          5

/* Tempest PVC definitions. */
#define CNXT_PVC_AVAILABLE_PERFORMANCE (4)
#define CNXT_PVC_HD_PERFORMANCE        (4)

/*************************************/
/* MPEG Shared RAM Definitions (MSR) */
/*************************************/

#define MSR_SIGNATURE_REG                                      (MSR_BASE + 0x00)
#define    MSR_SIGNATURE_MASK                                      0xFFFFFFFF
#define    MSR_SIGNATURE_SHIFT                                            0
#define       MSR_SIGNATURE_VALUE                                  0x12EBECCA

#define MSR_VERSION_REG                                        (MSR_BASE + 0x04)
#define    MSR_REV_MASK                                            0x0000000F
#define    MSR_REV_SHIFT                                                  0
#define    MSR_MINOR_REV_MASK                                      0x000000F0
#define    MSR_MINOR_REV_SHIFT                                            4
#define    MSR_MAJOR_REV_MASK                                      0x0000FF00
#define    MSR_MAJOR_REV_SHIFT                                            8
#define    MSR_CHIP_VER_REQ_MASK                                   0x00FF0000
#define    MSR_CHIP_VER_REQ_SHIFT                                         16
#define    MSR_UCODE_TYPE_MASK                                     0xFF000000
#define    MSR_UCODE_TYPE_SHIFT                                           24

#define MSR_CAPABILITIES_REG                                   (MSR_BASE + 0x08)
#define    MSR_PCR_TBL_VALID_MASK                                  0x00000001
#define    MSR_PCR_TBL_VALID_SHIFT                                        0
#define       MSR_PCR_TBL_VALID_VALUE                                (1UL<<0)
#define    MSR_PTS_TBL_VALID_MASK                                  0x00000002
#define    MSR_PTS_TBL_VALID_SHIFT                                        1
#define       MSR_PTS_TBL_VALID_VALUE                                (1UL<<1)
#define    MSR_ES_TBL_VALID_MASK                                   0x00000004
#define    MSR_ES_TBL_VALID_SHIFT                                         2
#define       MSR_ES_TBL_VALID_VALUE                                 (1UL<<2)
#define    MSR_USER_DATA_TBL_VALID_MASK                            0x00000008
#define    MSR_USER_DATA_TBL_VALID_SHIFT                                  3
#define       MSR_USER_DATA_TBL_VALID_VALUE                          (1UL<<3)
#define    MSR_ANCILL_DATA_TBL_VALID_MASK                          0x00000010
#define    MSR_ANCILL_DATA_TBL_VALID_SHIFT                                4
#define       MSR_ANCILL_DATA_TBL_VALID_VALUE                        (1UL<<4)

#define MSR_PCR_TBL_DESC_REG                                   (MSR_BASE + 0x10)

#define MSR_PTS_TBL_DESC_REG                                   (MSR_BASE + 0x14)
#define    MSR_PTS_TBL_OFFSET_MASK                                  0x0000FFFF
#define    MSR_PTS_TBL_OFFSET_SHIFT                                        0
#define    MSR_PTS_DESC_SIZE_MASK                                   0x00FF0000
#define    MSR_PTS_DESC_SIZE_SHIFT                                        16
#define    MSR_PTS_NO_DESCRIPTORS_MASK                              0xFF000000
#define    MSR_PTS_NO_DESCRIPTORS_SHIFT                                   24

#define MSR_ES_TBL_DESC_REG                                    (MSR_BASE + 0x18)
#define    MSR_ES_TBL_OFFSET_MASK                                  0x0000FFFF
#define    MSR_ES_TBL_OFFSET_SHIFT                                        0
#define    MSR_ES_DESC_SIZE_MASK                                   0x00FF0000
#define    MSR_ES_DESC_SIZE_SHIFT                                        16
#define    MSR_ES_NO_DESCRIPTORS_MASK                              0xFF000000
#define    MSR_ES_NO_DESCRIPTORS_SHIFT                                   24

#define MSR_USER_DATA_TBL_DESC_REG                             (MSR_BASE + 0x1C)
#define    MSR_USER_DATA_TBL_OFFSET_MASK                           0x0000FFFF
#define    MSR_USER_DATA_TBL_OFFSET_SHIFT                                 0
#define    MSR_USER_DATA_DESC_SIZE_MASK                            0x00FF0000
#define    MSR_USER_DATA_DESC_SIZE_SHIFT                                 16
#define    MSR_USER_DATA_NO_DESCRIPTORS_MASK                       0xFF000000
#define    MSR_USER_DATA_NO_DESCRIPTORS_SHIFT                            24

#define MSR_ANCILL_DATA_TBL_DESC_REG                           (MSR_BASE + 0x20)
#define    MSR_ANCILL_DATA_TBL_OFFSET_MASK                         0x0000FFFF
#define    MSR_ANCILL_DATA_TBL_OFFSET_SHIFT                               0
#define    MSR_ANCILL_DATA_DESC_SIZE_MASK                          0x00FF0000
#define    MSR_ANCILL_DATA_DESC_SIZE_SHIFT                               16
#define    MSR_ANCILL_DATA_NO_DESCRIPTORS_MASK                     0xFF000000
#define    MSR_ANCILL_DATA_NO_DESCRIPTORS_SHIFT                          24

/************************************************
 * MSR Buffer Descriptor Definitions and Macros *
 ************************************************/

#define MSR_BUFF_DESC_WRITE_OFFSET          (0)          /* The number of words offset this address is from the base of the buffer descriptor */
#define MSR_BUFF_DESC_WRITE_MASK            (0x0FFFFFFF) /* Mask for the valid data */
#define MSR_BUFF_DESC_READ_OFFSET           (1)          /* The number of words offset this address is from the base of the buffer descriptor */
#define MSR_BUFF_DESC_READ_MASK             (0x0FFFFFFF) /* Mask for the valid data */
#define MSR_BUFF_DESC_START_OFFSET          (2)          /* The number of words offset this address is from the base of the buffer descriptor */
#define MSR_BUFF_DESC_START_MASK            (0x0FFFFFFF) /* Mask for the valid data */
#define MSR_BUFF_DESC_END_OFFSET            (3)          /* The number of words offset this address is from the base of the buffer descriptor */
#define MSR_BUFF_DESC_END_MASK              (0x0FFFFFFF) /* Mask for the valid data */
#define MSR_BUFF_DESC_WRITE_WRAP_CNT_OFFSET (0)          /* The number of words offset this address is from the base of the buffer descriptor */
#define MSR_BUFF_DESC_WRITE_WRAP_CNT_MASK   (0xF0000000) /* Mask for the valid data */
#define MSR_BUFF_DESC_READ_WRAP_CNT_OFFSET  (1)          /* The number of words offset this address is from the base of the buffer descriptor */
#define MSR_BUFF_DESC_READ_WRAP_CNT_MASK    (0xF0000000) /* Mask for the valid data */
#define MSR_BUFF_DESC_LOW_WATERMARK_OFFSET  (4)          /* The number of words offset this address is from the base of the buffer descriptor */
#define MSR_BUFF_DESC_LOW_WATERMARK_MASK    (0x0FFFFFFF) /* Mask for the valid data */

/* Macro:      CNXT_MSR_BUFF_GET_WRITE_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The write address of the buffer.                                         */
#define CNXT_MSR_BUFF_GET_WRITE_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+MSR_BUFF_DESC_WRITE_OFFSET,MSR_BUFF_DESC_WRITE_MASK))

/* Macro:      CNXT_MSR_BUFF_SET_WRITE_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the write address of this buffer.     */
/* Returns:    Nothing.                                                                 */
#define CNXT_MSR_BUFF_SET_WRITE_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+MSR_BUFF_DESC_WRITE_OFFSET,MSR_BUFF_DESC_WRITE_MASK,(value)))

/* Macro:      CNXT_MSR_BUFF_GET_READ_ADDRESS                                           */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The read address of the buffer.                                          */
#define CNXT_MSR_BUFF_GET_READ_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+MSR_BUFF_DESC_READ_OFFSET,MSR_BUFF_DESC_START_MASK))

/* Macro:      CNXT_MSR_BUFF_SET_READ_ADDRESS                                           */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the read address of this buffer.      */
/* Returns:    Nothing.                                                                 */
#define CNXT_MSR_BUFF_SET_READ_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+MSR_BUFF_DESC_READ_OFFSET,MSR_BUFF_DESC_READ_MASK,(value)))

/* Macro:      CNXT_MSR_BUFF_GET_START_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The start address of the buffer.                                         */
#define CNXT_MSR_BUFF_GET_START_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+MSR_BUFF_DESC_START_OFFSET,MSR_BUFF_DESC_START_MASK))

/* Macro:      CNXT_MSR_BUFF_SET_START_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the start address of this buffer.     */
/* Returns:    Nothing.                                                                 */
#define CNXT_MSR_BUFF_SET_START_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+MSR_BUFF_DESC_START_OFFSET,MSR_BUFF_DESC_START_MASK,(value)))

/* Macro:      CNXT_MSR_BUFF_GET_END_ADDRESS                                            */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The end address of the buffer.                                           */
#define CNXT_MSR_BUFF_GET_END_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+MSR_BUFF_DESC_END_OFFSET,MSR_BUFF_DESC_END_MASK))

/* Macro:      CNXT_MSR_BUFF_SET_END_ADDRESS                                            */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the end address of this buffer.       */
/* Returns:    Nothing.                                                                 */
#define CNXT_MSR_BUFF_SET_END_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+MSR_BUFF_DESC_END_OFFSET,MSR_BUFF_DESC_END_MASK,(value)))

/* Macro:      CNXT_MSR_BUFF_GET_WRITE_WRAP_CNT                                         */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The write wrap count of the buffer.                                      */
#define CNXT_MSR_BUFF_GET_WRITE_WRAP_CNT(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+MSR_BUFF_DESC_WRITE_WRAP_CNT_OFFSET,MSR_BUFF_DESC_WRITE_WRAP_CNT_MASK))

/* Macro:      CNXT_MSR_BUFF_SET_WRITE_WRAP_CNT                                         */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the write wrap count of this buffer.  */
/* Returns:    Nothing.                                                                 */
#define CNXT_MSR_BUFF_SET_WRITE_WRAP_CNT(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+MSR_BUFF_DESC_WRITE_WRAP_CNT_OFFSET,MSR_BUFF_DESC_WRITE_WRAP_CNT_MASK,(value)))

/* Macro:      CNXT_MSR_BUFF_GET_READ_WRAP_CNT                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The read wrap count of the buffer.                                       */
#define CNXT_MSR_BUFF_GET_READ_WRAP_CNT(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+MSR_BUFF_DESC_READ_WRAP_CNT_OFFSET,MSR_BUFF_DESC_READ_WRAP_CNT_MASK))

/* Macro:      CNXT_MSR_BUFF_SET_READ_WRAP_CNT                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the read wrap count of this buffer.   */
/* Returns:    Nothing.                                                                 */
#define CNXT_MSR_BUFF_SET_READ_WRAP_CNT(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+MSR_BUFF_DESC_READ_WRAP_CNT_OFFSET,MSR_BUFF_DESC_READ_WRAP_CNT_MASK,(value)))

/* Macro:      CNXT_MSR_BUFF_GET_LOW_WATERMARK                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The low watermark threshold of the buffer.                               */
#define CNXT_MSR_BUFF_GET_LOW_WATERMARK(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+MSR_BUFF_DESC_LOW_WATERMARK_OFFSET,MSR_BUFF_DESC_LOW_WATERMARK_MASK))

/* Macro:      CNXT_MSR_BUFF_SET_LOW_WATERMARK                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the low watermark of this buffer.     */
/* Returns:    Nothing.                                                                 */
#define CNXT_MSR_BUFF_SET_LOW_WATERMARK(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+MSR_BUFF_DESC_LOW_WATERMARK_OFFSET,MSR_BUFF_DESC_LOW_WATERMARK_MASK,(value)))

#define HW_BUFFER_SPACE_AVAILABLE( desc )                                  \
   ((desc)->pWrite >= (desc)->pRead ?                                      \
      (desc)->pRead + ((desc)->pEnd - (desc)->pStart) - (desc)->pWrite :   \
      (desc)->pRead - (desc)->pWrite)

#define HW_BUFFER_DATA_AVAILABLE( desc )                                   \
   ((desc)->pWrite >= (desc)->pRead ?                                      \
      (desc)->pWrite - (desc)->pRead :                                     \
      (desc)->pWrite + ((desc)->pEnd - (desc)->pStart) - (desc)->pRead)

#define HW_BUFFER_WRITE_WORD( desc, word )                                 \
   do                                                                      \
   {                                                                       \
      *((desc)->pWrite) = (word);                                          \
      (desc)->pWrite += 1;                                                 \
      if ( (desc)->pWrite >= (desc)->pEnd )                                \
      {                                                                    \
         (desc)->pWrite = (desc)->pStart;                                  \
      }                                                                    \
   } while ( 0 )

#define HW_BUFFER_READ_WORD( desc, word )                                  \
   do                                                                      \
   {                                                                       \
      (word) = *((desc)->pRead);                                           \
      (desc)->pRead += 1;                                                  \
      if ( (desc)->pRead >= (desc)->pEnd )                                 \
      {                                                                    \
         (desc)->pRead = (desc)->pStart;                                   \
      }                                                                    \
   } while ( 0 )

/************************************************
 * Bitstream Processor (BSP) Definitions        *
 ************************************************/
#define TEMPEST_BSP_MAP        (TEMPEST_BASE + 0x010000)
#define    BSP_RAM                (TEMPEST_BSP_MAP + 0x0000)
#define    BSP_SHARED_RAM         (TEMPEST_BSP_MAP + 0x7000)
#define    VSR_BASE               BSP_SHARED_RAM
#define    VSR_SIZE               0x400

#define VSR_SIGNATURE_REG                                      (VSR_BASE + 0x00)
#define    VSR_SIGNATURE_MASK                                      0xFFFFFFFF
#define    VSR_SIGNATURE_SHIFT                                            0
#define       VSR_SIGNATURE_VALUE                                  0x12EBECCA

#define VSR_VERSION_REG                                        (VSR_BASE + 0x04)
#define VSR_CAPABILITIES_REG                                   (VSR_BASE + 0x08)
#define VSR_EXTENDED_CAPS_REG                                  (VSR_BASE + 0x0C)

#define VSR_CODEC_CONTROL_REG                                  (VSR_BASE + 0x10)
#define    VSR_CTRL_ENABLE_MASK                                    0x00000001
#define    VSR_CTRL_ENABLE_SHIFT                                          0
#define       VSR_CTRL_DISABLE                                       (0UL<<0)
#define       VSR_CTRL_ENABLE                                        (1UL<<0)
#define    VSR_CTRL_MULTI_STREAM_MASK                              0x00000002
#define    VSR_CTRL_MULTI_STREAM_SHIFT                                    1
#define       VSR_CTRL_SINGLE_STREAM                                 (0UL<<1)
#define       VSR_CTRL_MULTI_STREAM                                  (1UL<<1)
#define    VSR_CTRL_TV_STD_MASK                                    0x00000004
#define    VSR_CTRL_TV_STD_SHIFT                                          2
#define       VSR_CTRL_TV_NTSC                                       (0UL<<2)
#define       VSR_CTRL_TV_PAL                                        (1UL<<2)
#define    VSR_CTRL_TRIPLE_BUFFER_MASK                             0x00000008
#define    VSR_CTRL_TRIPLE_BUFFER_SHIFT                                   3
#define       VSR_CTRL_TRIPLE_BUFFER_DISABLE                         (0UL<<3)
#define       VSR_CTRL_TRIPLE_BUFFER_ENABLE                          (1UL<<3)
#define    VSR_CTRL_DRM0_PROG_TV_MASK                              0x00000010
#define    VSR_CTRL_DRM0_PROG_TV_SHIFT                                    4
#define       VSR_CTRL_DRM0_INTERLACED                               (0UL<<4)
#define       VSR_CTRL_DRM0_PROGRESSIVE                              (1UL<<4)
#define    VSR_CTRL_DRM1_PROG_TV_MASK                              0x00000020
#define    VSR_CTRL_DRM1_PROG_TV_SHIFT                                    5
#define       VSR_CTRL_DRM1_INTERLACED                               (0UL<<5)
#define       VSR_CTRL_DRM1_PROGRESSIVE                              (1UL<<5)

#define VSR_CODEC_STATUS_REG                                   (VSR_BASE + 0x14)
#define    VSR_CODEC_STAT_MASK                                     0x00000001
#define    VSR_CODEC_STAT_SHIFT                                           0
#define       VSR_CODEC_STAT_RESET                                   (0UL<<0)
#define       VSR_CODEC_STAT_READY                                   (1UL<<0)

#define VSR_INTERNAL_ERROR_REG                                 (VSR_BASE + 0x1C)
#define VSR_COMMAND_DESC_REG                                   (VSR_BASE + 0x20)
#define VSR_MESSAGE_DESC_REG                                   (VSR_BASE + 0x24)

#define VSR_STREAM_TBL_DESC_REG                                (VSR_BASE + 0x28)
#define    VSR_STR_DESC_OFFSET_MASK                                0x0000FFFF
#define    VSR_STR_DESC_OFFSET_SHIFT                                      0
#define    VSR_STR_DESC_SIZE_MASK                                  0x00FF0000
#define    VSR_STR_DESC_SIZE_SHIFT                                       16
#define    VSR_STR_DESC_COUNT_MASK                                 0xFF000000
#define    VSR_STR_DESC_COUNT_SHIFT                                      24

/*
 * The following definitions allow access to video stream descriptor
 * "registers".
 */
#define VIDEO_STREAM_TBL_ADDR (((*(LPREG)VSR_STREAM_TBL_DESC_REG) & VSR_STR_DESC_OFFSET_MASK) >> VSR_STR_DESC_OFFSET_SHIFT)
#define VIDEO_STREAM_TBL_SIZE (((*(LPREG)VSR_STREAM_TBL_DESC_REG) & VSR_STR_DESC_SIZE_MASK) >> VSR_STR_DESC_SIZE_SHIFT)

#define VID_STREAM_CTRL_REG_OFFSET                        (0x00)
#define VID_STREAM_BUF_INDICES_REG_OFFSET                 (0x04)
#define VID_STREAM_MSG_FILTER_REG_OFFSET                  (0x08)
#define VID_STREAM_EX_MSG_FILTER_REG_OFFSET               (0x0C)
#define VID_STREAM_STATUS_REG_OFFSET                      (0x10)
#define VID_STREAM_ERROR_REG_OFFSET                       (0x14)
#define VID_STREAM_SEQ_FORMAT_REG_OFFSET                  (0x18)
#define VID_STREAM_PICTURE_SIZE_REG_OFFSET                (0x1C)
#define VID_STREAM_DISPLAY_SIZE_REG_OFFSET                (0x20)
#define VID_STREAM_VBV_BUFF_SIZE_REG_OFFSET               (0x24)
#define VID_STREAM_BIT_RATE_REG_OFFSET                    (0x28)
#define VID_STREAM_GOP_TIME_CODE_REG_OFFSET               (0x2C)
#define VID_STREAM_SKIP_REPEAT_REG_OFFSET                 (0x30)
#define VID_STREAM_PICTURE_FORMAT_REG_OFFSET              (0x34)
#define VID_STREAM_FRAME_CENTER_OFFSET_REG_OFFSET         (0x38)
#define VID_STREAM_DISPLAY_WINDOW_SIZE_REG_OFFSET         (0x3C)
#define VID_STREAM_FRAME_NUMBER_REG_OFFSET                (0x40)
#define VID_STREAM_BIT_TIMEOUT_REG_OFFSET                 (0x44)
#define VID_STREAM_MAX_LUMA_SIZE_REG_OFFSET               (0x48)
#define VID_STREAM_PTS_DTS_OFFSET_REG_OFFSET              (0x4C)
#define VID_STREAM_INTERNAL_PTS_DELAY_OFFSET              (0x50)
#define VID_STREAM_ES_LOW_WATERMARK_REG_OFFSET            (0x54)
#define VID_STREAM_BUFFER_CONFIG_REG_OFFSET               (0x5C)
#define VID_STREAM_BUFFER_LUMA_ADDR_REG_OFFSET            (0x60)
#define VID_STREAM_BUFFER_CHROMA_ADDR_REG_OFFSET          (0x64)
#define VID_STREAM_BUFFER_LUMA_OFFSET_REG_OFFSET          (0x68)
#define VID_STREAM_BUFFER_CHROMA_OFFSET_REG_OFFSET        (0x6C)
#define VID_STREAM_DEINT_MCI_PARM_BUFF_ADDR_REG_OFFSET    (0x78)
#define VID_STREAM_DRM1_INC_REG_OFFSET                    (0x80)
#define VID_STREAM_FETCH_SIZE_REG_OFFSET                  (0x84)
#define VID_STREAM_DRM0_INC_REG_OFFSET                    (0x88)
#define VID_STREAM_PTS_ERROR_REG_OFFSET                   (0x8C)
#define VID_STREAM_TRICK_SPEED_REG_OFFSET                 (0x90)
#define VID_STREAM_IPP_DNSCL_CTRL0_REG_OFFSET             (0x94)
#define VID_STREAM_IPP_DNSCL_CTRL1_REG_OFFSET             (0x98)
#define VID_STREAM_IPP_DNSCL_CTRL2_REG_OFFSET             (0x9C)
#define VID_STREAM_IPP_DNSCL_CTRL3_REG_OFFSET             (0xA0)
#define VID_STREAM_DRM1_POS_REG_OFFSET                    (0xA4)
#define VID_STREAM_DRM0_POS_REG_OFFSET                    (0xA8)
#define VID_STREAM_DRM1_SIZE_REG_OFFSET                   (0xAC)
#define VID_STREAM_DRM0_SIZE_REG_OFFSET                   (0xB0)

#define VID_STREAM_CTRL_REG(x)            (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_CTRL_REG_OFFSET)
#define    VID_STR_CTRL_RUN_MASK                                   0x00000001
#define    VID_STR_CTRL_RUN_SHIFT                                         0
#define       VID_STR_CTRL_RUN_DISABLE                               (0UL<<0)
#define       VID_STR_CTRL_RUN_ENABLE                                (1UL<<0)
#define    VID_STR_CTRL_PAUSE_MASK                                 0x00000002
#define    VID_STR_CTRL_PAUSE_SHIFT                                       1
#define       VID_STR_CTRL_RUN                                       (0UL<<1)
#define       VID_STR_CTRL_PAUSE                                     (1UL<<1)
#define    VID_STR_CTRL_SYNC_MASK                                  0x00000004
#define    VID_STR_CTRL_SYNC_SHIFT                                        2
#define       VID_STR_CTRL_SYNC_DISABLE                              (0UL<<2)
#define       VID_STR_CTRL_SYNC_ENABLE                               (1UL<<2)
#define    VID_STR_CTRL_MODE_MASK                                  0x00000008
#define    VID_STR_CTRL_MODE_SHIFT                                        3
#define       VID_STR_CTRL_MODE_DECODE                               (0UL<<3)
#define       VID_STR_CTRL_MODE_ENCODE                               (1UL<<3)
#define    VID_STR_CTRL_SEQ_HDR_DATA_MASK                          0x00000010
#define    VID_STR_CTRL_SEQ_HDR_DATA_SHIFT                                4
#define       VID_STR_CTRL_SEQ_HDR_DATA_DISABLE                      (0UL<<4)
#define       VID_STR_CTRL_SEQ_HDR_DATA_ENABLE                       (1UL<<4)
#define    VID_STR_CTRL_GOP_HDR_DATA_MASK                          0x00000020
#define    VID_STR_CTRL_GOP_HDR_DATA_SHIFT                                5
#define       VID_STR_CTRL_GOP_HDR_DATA_DISABLE                      (0UL<<5)
#define       VID_STR_CTRL_GOP_HDR_DATA_ENABLE                       (1UL<<5)
#define    VID_STR_CTRL_PIC_HDR_DATA_MASK                          0x00000040
#define    VID_STR_CTRL_PIC_HDR_DATA_SHIFT                                6
#define       VID_STR_CTRL_PIC_HDR_DATA_DISABLE                      (0UL<<6)
#define       VID_STR_CTRL_PIC_HDR_DATA_ENABLE                       (1UL<<6)
#define    VID_STR_CTRL_ALL_USER_DATA_MASK                         0x00000070
#define    VID_STR_CTRL_ALL_USER_DATA_SHIFT                               4
#define       VID_STR_CTRL_ALL_USER_DATA_DISABLE                     (0UL<<4)
#define       VID_STR_CTRL_ALL_USER_DATA_ENABLE                      (7UL<<4)
#define    VID_STR_CTRL_SINGLE_PIC_MASK                            0x00000080
#define    VID_STR_CTRL_SINGLE_PIC_SHIFT                                  7
#define       VID_STR_CTRL_SINGLE_PIC_DISABLE                        (0UL<<7)
#define       VID_STR_CTRL_SINGLE_PIC_ENABLE                         (1UL<<7)
#define    VID_STR_CTRL_SEND_TO_DRM_MASK                           0x00000100
#define    VID_STR_CTRL_SEND_TO_DRM_SHIFT                                 8
#define       VID_STR_CTRL_SEND_TO_DRM_DISABLE                       (0UL<<8)
#define       VID_STR_CTRL_SEND_TO_DRM_ENABLE                        (1UL<<8)
#define    VID_STR_CTRL_DRM_INSTANCE_MASK                          0x00000200
#define    VID_STR_CTRL_DRM_INSTANCE_SHIFT                                9
#define    VID_STR_CTRL_DRM_PLANE_MASK                             0x00000400
#define    VID_STR_CTRL_DRM_PLANE_SHIFT                                  10
#define    VID_STR_CTRL_PRESCALE_DRM_MASK                          0x00000800
#define    VID_STR_CTRL_PRESCALE_DRM_SHIFT                               11
#define       VID_STR_CTRL_PRESCALE_DRM_DISABLE                     (0UL<<11)
#define       VID_STR_CTRL_PRESCALE_DRM_ENABLE                      (1UL<<11)
#define    VID_STR_CTRL_DEBLOCK_FILTER_MASK                        0x00001000
#define    VID_STR_CTRL_DEBLOCK_FILTER_SHIFT                             12
#define       VID_STR_CTRL_DEBLOCK_FILTER_DISABLE                   (0UL<<12)
#define       VID_STR_CTRL_DEBLOCK_FILTER_ENABLE                    (1UL<<12)
#define    VID_STR_CTRL_POST_PROCESS_MASK                          0x00002000
#define    VID_STR_CTRL_POST_PROCESS_SHIFT                               13
#define       VID_STR_CTRL_POST_PROCESS_DISABLE                     (0UL<<13)
#define       VID_STR_CTRL_POST_PROCESS_ENABLE                      (1UL<<13)
#define    VID_STR_CTRL_TRANS_SPEC_MASK                            0x00004000
#define    VID_STR_CTRL_TRANS_SPEC_SHIFT                                 14
#define       VID_STR_CTRL_TRANS_SPEC_DVB                           (0UL<<14)
#define       VID_STR_CTRL_TRANS_SPEC_DIRECTV                       (1UL<<14)
#define    VID_STR_CTRL_PIC_DISPLAY_MASK                           0x00008000
#define    VID_STR_CTRL_PIC_DISPLAY_SHIFT                                15
#define       VID_STR_CTRL_PIC_DISPLAY                              (0UL<<15)
#define       VID_STR_CTRL_PIC_PAUSE                                (1UL<<15)
#define    VID_STR_CTRL_CONFORMANCE_MASK                           0x00030000
#define    VID_STR_CTRL_CONFORMANCE_SHIFT                                16
#define       VID_STR_CTRL_CONFORMANCE_STRICT                       (0UL<<16)
#define       VID_STR_CTRL_CONFORMANCE_TIGHT                        (1UL<<16)
#define       VID_STR_CTRL_CONFORMANCE_RELAXED                      (2UL<<16)
#define       VID_STR_CTRL_CONFORMANCE_LOOSE                        (3UL<<16)
#define    VID_STR_CTRL_DEINTERLACE_MASK                           0x00040000
#define    VID_STR_CTRL_DEINTERLACE_SHIFT                                18
#define       VID_STR_CTRL_DEINTERLACE_SIMPLE                       (0UL<<18)
#define       VID_STR_CTRL_DEINTERLACE_HW                           (1UL<<18)
#define    VID_STR_CTRL_INPUT_MODE_MASK                            0x00080000
#define    VID_STR_CTRL_INPUT_MODE_SHIFT                                 19
#define       VID_STR_CTRL_INPUT_MODE_DIGITAL                       (0UL<<19)
#define       VID_STR_CTRL_INPUT_MODE_ANALOG                        (1UL<<19)
#define    VID_STR_CTRL_PAN_SCAN_MASK                              0x00100000
#define    VID_STR_CTRL_PAN_SCAN_SHIFT                                   20
#define       VID_STR_CTRL_LETTERBOX                                (0UL<<20)
#define       VID_STR_CTRL_PAN_SCAN                                 (1UL<<20)
#define    VID_STR_CTRL_INPUT_SOURCE_MASK                          0x00200000
#define    VID_STR_CTRL_INPUT_SOURCE_SHIFT                               21
#define       VID_STR_CTRL_INPUT_SOURCE_EVC                         (0UL<<21)
#define       VID_STR_CTRL_INPUT_SOURCE_IMP                         (1UL<<21)
#define    VID_STR_CTRL_CMD_LIST_MODE_MASK                         0x00400000
#define    VID_STR_CTRL_CMD_LIST_MODE_SHIFT                              22
#define       VID_STR_CTRL_CMD_LIST_MODE_DISABLE                    (0UL<<22)
#define       VID_STR_CTRL_CMD_LIST_MODE_ENABLE                     (1UL<<22)
#define    VID_STR_CTRL_SEND_TO_2ND_DRM_MASK                       0x01000000
#define    VID_STR_CTRL_SEND_TO_2ND_DRM_SHIFT                            24
#define       VID_STR_CTRL_SEND_TO_2ND_DRM_DISABLE                  (0UL<<24)
#define       VID_STR_CTRL_SEND_TO_2ND_DRM_ENABLE                   (1UL<<24)
#define    VID_STR_CTRL_2ND_DRM_INSTANCE_MASK                      0x02000000
#define    VID_STR_CTRL_2ND_DRM_INSTANCE_SHIFT                           25
#define    VID_STR_CTRL_2ND_DRM_PLANE_MASK                         0x04000000
#define    VID_STR_CTRL_2ND_DRM_PLANE_SHIFT                              26
#define    VID_STR_CTRL_PRESCALE_2ND_DRM_MASK                      0x08000000
#define    VID_STR_CTRL_PRESCALE_2ND_DRM_SHIFT                           27
#define       VID_STR_CTRL_PRESCALE_2ND_DRM_DISABLE                 (0UL<<27)
#define       VID_STR_CTRL_PRESCALE_2ND_DRM_ENABLE                  (1UL<<27)
#define    VID_STR_CTRL_REPEAT_METHOD_MASK                         0x30000000
#define    VID_STR_CTRL_REPEAT_METHOD_SHIFT                              28
#define       VID_STR_CTRL_AUTO_REPEAT                              (0UL<<28)
#define       VID_STR_CTRL_FIELD_REPEAT                             (1UL<<28)
#define       VID_STR_CTRL_FRAME_REPEAT                             (2UL<<28)
#define       VID_STR_CTRL_AUTO_DEINTERLACE                         (3UL<<28)
#define    VID_STR_CTRL_PAUSE_PICTURE_MASK                         0xC0000000
#define    VID_STR_CTRL_PAUSE_PICTURE_SHIFT                              30
#define       VID_STR_CTRL_PAUSE_PICTURE_ANY                        (0UL<<30)
#define       VID_STR_CTRL_PAUSE_PICTURE_I_OR_P                     (2UL<<30)
#define       VID_STR_CTRL_PAUSE_PICTURE_I                          (3UL<<30)

#define VID_STREAM_BUF_INDICES_REG(x)  (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BUF_INDICES_REG_OFFSET)
#define    VID_STR_BUF_ES_MASK                                     0x000000FF
#define    VID_STR_BUF_ES_SHIFT                                           0
#define    VID_STR_BUF_USER_DATA_MASK                              0x0000FF00
#define    VID_STR_BUF_USER_DATA_SHIFT                                    8
#define    VID_STR_BUF_STC_MASK                                    0x00030000
#define    VID_STR_BUF_STC_SHIFT                                         16

#define VID_STREAM_MSG_FILTER_REG(x)                  (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_MSG_FILTER_REG_OFFSET)
#define VID_STREAM_EX_MSG_FILTER_REG(x)               (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_EX_MSG_FILTER_REG_OFFSET)
#define VID_STREAM_STATUS_REG(x)                      (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_STATUS_REG_OFFSET)
#define VID_STREAM_ERROR_REG(x)                       (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_ERROR_REG_OFFSET)

#define VID_STREAM_SEQ_FORMAT_REG(x)                  (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_SEQ_FORMAT_REG_OFFSET)
#define    VID_STR_FMT_MPEG_MASK                                   0x00000001
#define    VID_STR_FMT_MPEG_SHIFT                                         0
#define       VID_STR_FMT_MPEG_1                                     (0UL<<0)
#define       VID_STR_FMT_MPEG_2                                     (1UL<<0)
#define    VID_STR_FMT_PARMS_CONSTRAINED_MASK                      0x00000002
#define    VID_STR_FMT_PARMS_CONSTRAINED_SHIFT                            1
#define       VID_STR_FMT_PARMS_NOT_CONSTRAINED                      (0UL<<1)
#define       VID_STR_FMT_PARMS_CONSTRAINED                          (1UL<<1)
#define    VID_STR_FMT_PROGRESSIVE_MASK                            0x00000004
#define    VID_STR_FMT_PROGRESSIVE_SHIFT                                  2
#define       VID_STR_FMT_INTERLACED                                 (0UL<<2)
#define       VID_STR_FMT_PROGRESSIVE                                (1UL<<2)
#define    VID_STR_FMT_LOW_DELAY_MASK                              0x00000008
#define    VID_STR_FMT_LOW_DELAY_SHIFT                                    3
#define       VID_STR_FMT_NOT_LOW_DELAY                              (0UL<<3)
#define       VID_STR_FMT_LOW_DELAY                                  (1UL<<3)
#define    VID_STR_FMT_SEQ_EXT_PRESENT_MASK                        0x00000010
#define    VID_STR_FMT_SEQ_EXT_PRESENT_SHIFT                              4
#define       VID_STR_FMT_SEQ_EXT_NOT_PRESENT                        (0UL<<4)
#define       VID_STR_FMT_SEQ_EXT_PRESENT                            (1UL<<4)
#define    VID_STR_FMT_COYRIGHT_MASK                               0x00000020
#define    VID_STR_FMT_COPYRIGHT_SHIFT                                    5
#define       VID_STR_FMT_NOT_COPYRIGHT                              (0UL<<5)
#define       VID_STR_FMT_COYRIGHT                                   (1UL<<5)
#define    VID_STR_FMT_ORIGINAL_MASK                               0x00000040
#define    VID_STR_FMT_ORIGINAL_SHIFT                                     6
#define       VID_STR_FMT_NOT_ORIGINAL                               (0UL<<6)
#define       VID_STR_FMT_ORIGINAL                                   (1UL<<6)
#define    VID_STR_FMT_SEQ_VALID_MASK                              0x00000080
#define    VID_STR_FMT_SEQ_VALID_SHIFT                                    7
#define       VID_STR_FMT_SEQ_NOT_VALID                              (0UL<<7)
#define       VID_STR_FMT_SEQ_VALID                                  (1UL<<7)
#define    VID_STR_FMT_ASPECT_RATIO_MASK                           0x0000F000
#define    VID_STR_FMT_ASPECT_RATIO_SHIFT                                12
#define       VID_STR_ASPECT_RATIO_SQUARE                           (1UL<<12)
#define       VID_STR_ASPECT_RATIO_4_3                              (2UL<<12)
#define       VID_STR_ASPECT_RATIO_16_9                             (3UL<<12)
#define    VID_STR_FMT_FRAME_RATE_MASK                             0x000F0000
#define    VID_STR_FMT_FRAME_RATE_SHIFT                                  16
#define       VID_STR_FRAME_RATE_24000                              (1UL<<16)
#define       VID_STR_FRAME_RATE_24                                 (2UL<<16)
#define       VID_STR_FRAME_RATE_25                                 (3UL<<16)
#define       VID_STR_FRAME_RATE_30000                              (4UL<<16)
#define       VID_STR_FRAME_RATE_30                                 (5UL<<16)
#define       VID_STR_FRAME_RATE_50                                 (6UL<<16)
#define       VID_STR_FRAME_RATE_60000                              (7UL<<16)
#define       VID_STR_FRAME_RATE_60                                 (8UL<<16)
#define    VID_STR_FMT_VIDEO_FMT_MASK                              0x00700000
#define    VID_STR_FMT_VIDEO_FMT_SHIFT                                   20
#define       VID_STR_VIDEO_FMT_420                                 (1UL<<20)
#define       VID_STR_VIDEO_FMT_422                                 (2UL<<20)
#define       VID_STR_VIDEO_FMT_444                                 (3UL<<20)
#define    VID_STR_FMT_PROFILE_LEVEL_MASK                          0xFF000000
#define    VID_STR_FMT_PROFILE_LEVEL_SHIFT                               24

#define VID_STREAM_PICTURE_SIZE_REG(x)                (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_PICTURE_SIZE_REG_OFFSET)
#define    VID_STR_PIC_WIDTH_MASK                                  0x0000FFFF
#define    VID_STR_PIC_WIDTH_SHIFT                                        0
#define    VID_STR_PIC_HEIGHT_MASK                                 0xFFFF0000
#define    VID_STR_PIC_HEIGHT_SHIFT                                      16

#define VID_STREAM_DISPLAY_SIZE_REG(x)                (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DISPLAY_SIZE_REG_OFFSET)
#define VID_STREAM_VBV_BUFF_SIZE_REG(x)               (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_VBV_BUFF_SIZE_REG_OFFSET)
#define VID_STREAM_BIT_RATE_REG(x)                    (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BIT_RATE_REG_OFFSET)
#define VID_STREAM_GOP_TIME_CODE_REG(x)               (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_GOP_TIME_CODE_REG_OFFSET)

#define VID_STREAM_SKIP_REPEAT_REG(x)                 (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_SKIP_REPEAT_REG_OFFSET)
#define    VID_STR_SKIP_MASK                                       0x0000FFFF
#define    VID_STR_SKIP_SHIFT                                             0
#define    VID_STR_REPEAT_MASK                                     0xFFFF0000
#define    VID_STR_REPEAT_SHIFT                                          16

#define VID_STREAM_PICTURE_FORMAT_REG(x)              (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_PICTURE_FORMAT_REG_OFFSET)
#define    VID_STR_PIC_REPEAT_FIRST_FIELD_MASK                     0x00000001
#define    VID_STR_PIC_REPEAT_FIRST_FIELD_SHIFT                           0
#define    VID_STR_PIC_TOP_FIELD_FIRST_MASK                        0x00000002
#define    VID_STR_PIC_TOP_FIELD_FIRST_SHIFT                              1
#define    VID_STR_PIC_PROGRESSIVE_FRAME_MASK                      0x00000004
#define    VID_STR_PIC_PROGRESSIVE_FRAME_SHIFT                            2
#define       VID_STR_PIC_PROGRESSIVE_FRAME_INTERLACED               (0UL<<2)
#define       VID_STR_PIC_PROGRESSIVE_FRAME_PROGRESSIVE              (1UL<<2)
#define    VID_STR_PIC_DISPLAY_EXT_MASK                            0x00000008
#define    VID_STR_PIC_DISPLAY_EXT_SHIFT                                  3
#define       VID_STR_PIC_DISPLAY_EXT_NOT_PRESENT                    (0UL<<3)
#define       VID_STR_PIC_DISPLAY_EXT_PRESENT                        (1UL<<3)
#define    VID_STR_PIC_CODING_TYPE_MASK                            0x00000700
#define    VID_STR_PIC_CODING_TYPE_SHIFT                                  8
#define       VID_STR_PIC_CODING_TYPE_I                              (1UL<<8)
#define       VID_STR_PIC_CODING_TYPE_P                              (2UL<<8)
#define       VID_STR_PIC_CODING_TYPE_B                              (3UL<<8)
#define    VID_STR_PIC_STRUCTURE_MASK                              0x00001800
#define    VID_STR_PIC_STRUCTURE_SHIFT                                   11 
#define       VID_STR_PIC_STRUCTURE_TOP                              (1UL<<11)
#define       VID_STR_PIC_STRUCTURE_BOTTOM                           (2UL<<11)
#define       VID_STR_PIC_STRUCTURE_FRAME                            (3UL<<11)

#define VID_STREAM_FRAME_CENTER_OFFSET_REG(x)         (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_FRAME_CENTER_OFFSET_REG_OFFSET)
#define VID_STREAM_DISPLAY_WINDOW_SIZE_REG(x)         (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DISPLAY_WINDOW_SIZE_REG_OFFSET)
#define VID_STREAM_FRAME_NUMBER_REG(x)                (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_FRAME_NUMBER_REG_OFFSET)
#define VID_STREAM_BIT_TIMEOUT_REG(x)                 (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BIT_TIMEOUT_REG_OFFSET)
#define VID_STREAM_MAX_LUMA_SIZE_REG(x)               (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_MAX_LUMA_SIZE_REG_OFFSET)
#define VID_STREAM_PTS_DTS_OFFSET_REG(x)              (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_PTS_DTS_OFFSET_REG_OFFSET)
#define VID_STREAM_INTERNAL_PTS_DELAY(x)              (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_INTERNAL_PTS_DELAY_OFFSET)
#define VID_STREAM_ES_LOW_WATERMARK_REG(x)            (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_ES_LOW_WATERMARK_REG_OFFSET)

#define VID_STREAM_BUFFER_CONFIG_REG(x)               (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BUFFER_CONFIG_REG_OFFSET)
#define    VID_STR_BUF_PITCH_MASK                                  0x0000FFFF
#define    VID_STR_BUF_COUNT_MASK                                  0xFFFF0000

#define VID_STREAM_BUFFER_LUMA_ADDR_REG(x)            (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BUFFER_LUMA_ADDR_REG_OFFSET)
#define VID_STREAM_BUFFER_CHROMA_ADDR_REG(x)          (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BUFFER_CHROMA_ADDR_REG_OFFSET)
#define VID_STREAM_BUFFER_LUMA_OFFSET_REG(x)          (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BUFFER_LUMA_OFFSET_REG_OFFSET)
#define VID_STREAM_BUFFER_CHROMA_OFFSET_REG(x)        (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_BUFFER_CHROMA_OFFSET_REG_OFFSET)
#define VID_STREAM_DEINT_MCI_PARM_BUFF_ADDR_REG(x)    (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DEINT_MCI_PARM_BUFF_ADDR_REG_OFFSET)

/* note  VID_STREAM_FETCH_SIZE_DRM1_REG is the same location as VID_STREAM_DEINT_MCI_PARM_BUFF_ADDR_REG */
#define VID_STREAM_FETCH_SIZE_DRM1_REG(x)             (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DEINT_MCI_PARM_BUFF_ADDR_REG_OFFSET)

#define VID_STREAM_FETCH_SIZE_REG(x)                  (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_FETCH_SIZE_REG_OFFSET)
#define VID_STR_FETCH_SIZE_X_MASK                                  0x00000FFF
#define VID_STR_FETCH_SIZE_Y_MASK                                  0x0FFF0000

#define VID_STREAM_DRM0_INC_REG(x)                    (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DRM0_INC_REG_OFFSET)
#define VID_STREAM_DRM1_INC_REG(x)                    (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DRM1_INC_REG_OFFSET)
#define VID_STR_INC_X_MASK                                         0x0000FFFF
#define VID_STR_INC_Y_MASK                                         0xFFFF0000

#define VID_STREAM_PTS_ERROR_REG(x)                   (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_PTS_ERROR_REG_OFFSET)
#define VID_STREAM_TRICK_SPEED_REG(x)                 (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_TRICK_SPEED_REG_OFFSET)

#define VID_STREAM_IPP_DNSCL_CTRL0_REG(x)             (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_IPP_DNSCL_CTRL0_REG_OFFSET)
#define    VID_STR_IPP_DNSCL_CTRL0_DRM0_VALID_MASK                 0x00000010
#define       VID_STR_IPP_DNSCL_CTRL0_DRM0_VALID                   0x00000010
#define       VID_STR_IPP_DNSCL_CTRL0_DRM0_INVALID                 0x00000000
#define    VID_STR_IPP_DNSCL_CTRL0_DRM1_VALID_MASK                 0x00000020
#define       VID_STR_IPP_DNSCL_CTRL0_DRM1_VALID                   0x00000020
#define       VID_STR_IPP_DNSCL_CTRL0_DRM1_INVALID                 0x00000000
#define    VID_STR_IPP_DNSCL_CTRL0_DRM0_NEW_CFG_MASK               0x00000040
#define       VID_STR_IPP_DNSCL_CTRL0_DRM0_NEW_CFG                 0x00000040
#define       VID_STR_IPP_DNSCL_CTRL0_DRM0_NO_NEW_CFG              0x00000000
#define    VID_STR_IPP_DNSCL_CTRL0_DRM1_NEW_CFG_MASK               0x00000080
#define       VID_STR_IPP_DNSCL_CTRL0_DRM1_NEW_CFG                 0x00000080
#define       VID_STR_IPP_DNSCL_CTRL0_DRM1_NO_NEW_CFG              0x00000000

#define VID_STREAM_IPP_DNSCL_CTRL1_REG(x)             (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_IPP_DNSCL_CTRL1_REG_OFFSET)
#define VID_STREAM_IPP_DNSCL_CTRL2_REG(x)             (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_IPP_DNSCL_CTRL2_REG_OFFSET)
#define VID_STREAM_IPP_DNSCL_CTRL3_REG(x)             (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_IPP_DNSCL_CTRL3_REG_OFFSET)
#define VID_STREAM_DRM1_POS_REG(x)                    (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DRM1_POS_REG_OFFSET)
#define VID_STREAM_DRM0_POS_REG(x)                    (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DRM0_POS_REG_OFFSET)
#define VID_STREAM_DRM1_SIZE_REG(x)                   (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DRM1_SIZE_REG_OFFSET)
#define VID_STREAM_DRM0_SIZE_REG(x)                   (TEMPEST_BSP_MAP + VIDEO_STREAM_TBL_ADDR + ((x)*VIDEO_STREAM_TBL_SIZE) + VID_STREAM_DRM0_SIZE_REG_OFFSET)


#define VSR_ENCODE_TBL_DESC_REG                                (VSR_BASE + 0x2C)
#define VSR_BSP_UCODE_TBL_DESC_REG                             (VSR_BASE + 0x30)
#define VSR_MVP_UCODE_TBL_DESC_REG                             (VSR_BASE + 0x34)
#define VSR_DISPLAY_LIST_DESC_REG                              (VSR_BASE + 0x38)
#define VSR_SYNC_WINDOW_REG                                    (VSR_BASE + 0x3C)

#define    BSP_BASE               (TEMPEST_BSP_MAP + 0x8000)
#define    HOST_VIDEO_BASE        BSP_BASE

#define PVC_CONTROL_REG                                 (HOST_VIDEO_BASE + 0x00)
#define    PVC_CTRL_PVC_ENABLE_MASK                                0x00000001
#define    PVC_CTRL_PVC_ENABLE_SHIFT                                      0
#define       PVC_CTRL_PVC_DISABLE                                   (0UL<<0)
#define       PVC_CTRL_PVC_ENABLE                                    (1UL<<0)
#define    PVC_CTRL_BSP_RUN_MASK                                   0x00000002
#define    PVC_CTRL_BSP_RUN_SHIFT                                         1
#define       PVC_CTRL_BSP_RESET                                     (0UL<<1)
#define       PVC_CTRL_BSP_RUN                                       (1UL<<1)
#define    PVC_CTRL_MVP_RUN_MASK                                   0x00000004
#define    PVC_CTRL_MVP_RUN_SHIFT                                         2
#define       PVC_CTRL_MVP_RESET                                     (0UL<<2)
#define       PVC_CTRL_MVP_RUN                                       (1UL<<2)
#define    PVC_CTRL_PVC_BREAK_MASK                                 0x00000008
#define    PVC_CTRL_PVC_BREAK_SHIFT                                       3
#define       PVC_CTRL_PVC_RUN                                       (0UL<<3)
#define       PVC_CTRL_PVC_BREAK                                     (1UL<<3)
#define    PVC_CTRL_LOWPOW_CLK_DIV_MASK                            0x000000F0
#define    PVC_CTRL_LOWPOW_CLK_DIV_SHIFT                                  4

#define PVC_STATUS_REG                                  (HOST_VIDEO_BASE + 0x04)
#define    PVC_STAT_BSP_STATUS_MASK                                0x00000001
#define    PVC_STAT_BSP_STATUS_SHIFT                                      0
#define       PVC_STAT_BSP_RESET                                     (0UL<<0)
#define       PVC_STAT_BSP_READY                                     (1UL<<0)
#define    PVC_STAT_MVP_STATUS_MASK                                0x00000002
#define    PVC_STAT_MVP_STATUS_SHIFT                                      1
#define       PVC_STAT_MVP_RESET                                     (0UL<<1)
#define       PVC_STAT_MVP_READY                                     (1UL<<1)

#define BITSTREAM_MEM_IFACE_CTRL_REG                    (HOST_VIDEO_BASE + 0x08)
#define MOTION_COMP_MEM_IFACE_CTRL_REG                  (HOST_VIDEO_BASE + 0x0C)

#define HOST_VID_INT_ENABLE_REG                         (HOST_VIDEO_BASE + 0x10)
#define HOST_VID_INT_STATUS_REG                         (HOST_VIDEO_BASE + 0x14)
#define    HVID_BSP_PROC_EXCEPT_MASK                               0x00000001
#define    HVID_BSP_PROC_EXCEPT_SHIFT                                     0
#define       HVID_BSP_PROC_EXCEPT                                   (1UL<<0)
#define    HVID_MVP_PROC_EXCEPT_MASK                               0x00000002
#define    HVID_MVP_PROC_EXCEPT_SHIFT                                     1
#define       HVID_MVP_PROC_EXCEPT                                   (1UL<<1)
#define    HVID_BCP_HSX_BUS_ERR_MASK                               0x00000004
#define    HVID_BCP_HSX_BUS_ERR_SHIFT                                     2
#define       HVID_BCP_HSX_BUS_ERR                                   (1UL<<2)
#define    HVID_MBF_HSX_BUS_ERR_MASK                               0x00000008
#define    HVID_MBF_HSX_BUS_ERR_SHIFT                                     3
#define       HVID_MBF_HSX_BUS_ERR                                   (1UL<<3)
#define    HVID_MBP_HSX_BUS_ERR_MASK                               0x00000010
#define    HVID_MBP_HSX_BUS_ERR_SHIFT                                     4
#define       HVID_MBP_HSX_BUS_ERR                                   (1UL<<4)
#define    HVID_BSP_HSX_BUS_ERR_MASK                               0x00000020
#define    HVID_BSP_HSX_BUS_ERR_SHIFT                                     5
#define       HVID_BSP_HSX_BUS_ERR                                   (1UL<<5)
#define    HVID_MVP_HSX_BUS_ERR_MASK                               0x00000040
#define    HVID_MVP_HSX_BUS_ERR_SHIFT                                     6
#define       HVID_MVP_HSX_BUS_ERR                                   (1UL<<6)
#define    HVID_UCODE_INT_MASK                                     0x00000080
#define    HVID_UCODE_INT_SHIFT                                           7
#define       HVID_UCODE_INT                                         (1UL<<7)
#define    HVID_MBF_FIFO_ORUN_MASK                                 0x00000100
#define    HVID_MBF_FIFO_ORUN_SHIFT                                       8
#define       HVID_MBF_FIFO_ORUN                                     (1UL<<8)
#define    HVID_MBP_FIFO_URUN_MASK                                 0x00000200
#define    HVID_MBP_FIFO_URUN_SHIFT                                       9
#define       HVID_MBP_FIFO_URUN                                     (1UL<<9)

#define VID_UCODE_INT_ENABLE_REG                       (HOST_VIDEO_BASE + 0x20)
#define VID_UCODE_INT_RESET_STATUS_REG                 (HOST_VIDEO_BASE + 0x24)
#define VID_UCODE_INT_SET_STATUS_REG                   (HOST_VIDEO_BASE + 0x28)
#define    PVC_INT_BSP_READY_MASK                                  0x00000001
#define    PVC_INT_BSP_READY_SHIFT                                        0
#define       PVC_INT_BSP_READY                                      (1UL<<0)
#define    PVC_INT_BSP_BRKPT_MASK                                  0x00000002
#define    PVC_INT_BSP_BRKPT_SHIFT                                        1
#define       PVC_INT_BSP_BRKPT                                      (1UL<<1)
#define    PVC_INT_BSP_INTERNAL_ERR_MASK                           0x00000004
#define    PVC_INT_BSP_INTERNAL_ERR_SHIFT                                 2
#define       PVC_INT_BSP_INTERNAL_ERR                               (1UL<<2)
#define    PVC_INT_BSP_TEST_COMPLETE_MASK                          0x00000008
#define    PVC_INT_BSP_TEST_COMPLETE_SHIFT                                3
#define       PVC_INT_BSP_TEST_COMPLETE                              (1UL<<3)
#define    PVC_INT_MVP_READY_MASK                                  0x00000010
#define    PVC_INT_MVP_READY_SHIFT                                        4
#define       PVC_INT_MVP_READY                                      (1UL<<4)
#define    PVC_INT_MVP_BRKPT_MASK                                  0x00000020
#define    PVC_INT_MVP_BRKPT_SHIFT                                        5
#define       PVC_INT_MVP_BRKPT                                      (1UL<<5)
#define    PVC_INT_MVP_INTERNAL_ERR_MASK                           0x00000040
#define    PVC_INT_MVP_INTERNAL_ERR_SHIFT                                 6
#define       PVC_INT_MVP_INTERNAL_ERR                               (1UL<<6)
#define    PVC_INT_MVP_TEST_COMPLETE_MASK                          0x00000080
#define    PVC_INT_MVP_TEST_COMPLETE_SHIFT                                7
#define       PVC_INT_MVP_TEST_COMPLETE                              (1UL<<7)
#define    PVC_INT_CMD_ACCEPTED_MASK                               0x00000100
#define    PVC_INT_CMD_ACCEPTED_SHIFT                                     8
#define       PVC_INT_CMD_ACCEPTED                                   (1UL<<8)
#define    PVC_INT_CMD_BUF_EMPTY_MASK                              0x00000200
#define    PVC_INT_CMD_BUF_EMPTY_SHIFT                                    9
#define       PVC_INT_CMD_BUF_EMPTY                                  (1UL<<9)
#define    PVC_INT_MSG_READY_MASK                                  0x00000400
#define    PVC_INT_MSG_READY_SHIFT                                       10
#define       PVC_INT_MSG_READY                                     (1UL<<10)
#define    PVC_INT_MSG_BUF_OFLOW_MASK                              0x00000800
#define    PVC_INT_MSG_BUF_OFLOW_SHIFT                                   11
#define       PVC_INT_MSG_BUF_OFLOW                                 (1UL<<11)
#define    PVC_INT_CODEC_ENABLED_MASK                              0x00001000
#define    PVC_INT_CODEC_ENABLED_SHIFT                                   12
#define       PVC_INT_CODEC_ENABLED                                 (1UL<<12)
#define    PVC_INT_CODEC_DISABLED_MASK                             0x00002000
#define    PVC_INT_CODEC_DISABLED_SHIFT                                  13
#define       PVC_INT_CODEC_DISABLED                                (1UL<<13)

/*
 * PVC Decode Command Descriptor definitions
 */
#define PVC_DECODE_CMD_DESC_CTRL_OFFSET                                0x00
#define    PVC_DECODE_CMD_CTRL_LEN_MASK                            0x0000FF00
#define    PVC_DECODE_CMD_CTRL_LEN_SHIFT                                  8
#define    PVC_DECODE_CMD_CTRL_CMD_MASK                            0x000000FF
#define    PVC_DECODE_CMD_CTRL_CMD_SHIFT                                  0
#define       PVC_DECODE_CMD_NULL                                         0
#define       PVC_DECODE_CMD_DECODE                                       1
#define       PVC_DECODE_CMD_DISPLAY                                      2
#define       PVC_DECODE_CMD_SET_CONTEXT                                  3
#define       PVC_DECODE_CMD_TAG                                          4

#define PVC_DECODE_CMD_DESC_FLAGS_OFFSET                               0x04
#define    PVC_DECODE_CMD_FLAG_ES_INDEX_MASK                       0x000000FF
#define    PVC_DECODE_CMD_FLAG_ES_INDEX_SHIFT                             0
#define    PVC_DECODE_CMD_FLAG_DECODE_INDEX_MASK                   0x00003F00
#define    PVC_DECODE_CMD_FLAG_DECODE_INDEX_SHIFT                         8
#define    PVC_DECODE_CMD_FLAG_FORWARD_REF_INDEX_MASK              0x000FC000
#define    PVC_DECODE_CMD_FLAG_FORWARD_REF_INDEX_SHIFT                   14
#define    PVC_DECODE_CMD_FLAG_BACKWARD_REF_INDEX_MASK             0x03F00000
#define    PVC_DECODE_CMD_FLAG_BACKWARD_REF_INDEX_SHIFT                  20
#define    PVC_DECODE_CMD_FLAG_PTS_PRESENT_MASK                    0x04000000
#define    PVC_DECODE_CMD_FLAG_PTS_PRESENT_SHIFT                         26
#define       PVC_DECODE_CMD_FLAG_PTS_NOT_PRESENT                   (0UL<<26)
#define       PVC_DECODE_CMD_FLAG_PTS_PRESENT                       (1UL<<26)
#define    PVC_DECODE_CMD_FLAG_FRAME_MASK                          0x08000000
#define    PVC_DECODE_CMD_FLAG_FRAME_SHIFT                               27
#define       PVC_DECODE_CMD_FLAG_PICTURE_BASED                     (0UL<<27)
#define       PVC_DECODE_CMD_FLAG_FIELD_BASED                       (0UL<<27)
#define       PVC_DECODE_CMD_FLAG_FRAME_BASED                       (1UL<<27)
#define    PVC_DECODE_CMD_FLAG_TERMINATE_MASK                      0x10000000
#define    PVC_DECODE_CMD_FLAG_TERMINATE_SHIFT                           28
#define       PVC_DECODE_CMD_FLAG_TERMINATE                         (1UL<<28)
#define    PVC_DECODE_CMD_FLAG_OVERWRITE_MASK                      0x10000000
#define    PVC_DECODE_CMD_FLAG_OVERWRITE_SHIFT                           28
#define       PVC_DECODE_CMD_FLAG_OVERWRITE                         (1UL<<28)
#define    PVC_DECODE_CMD_FLAG_FIELD_ORDER_MASK                    0x20000000
#define    PVC_DECODE_CMD_FLAG_FIELD_ORDER_SHIFT                         29
#define       PVC_DECODE_CMD_FLAG_BOTTOM_FIELD_FIRST                (0UL<<29)
#define       PVC_DECODE_CMD_FLAG_TOP_FIELD_FIRST                   (1UL<<29)
#define    PVC_DECODE_CMD_FLAG_REPEAT_MASK                         0x40000000
#define    PVC_DECODE_CMD_FLAG_REPEAT_SHIFT                              30
#define       PVC_DECODE_CMD_FLAG_REPEAT                            (1UL<<30)

#define PVC_DECODE_CMD_DESC_ADDR_OFFSET                                0x08

#define PVC_DECODE_CMD_DESC_PTS_OFFSET                                 0x0C

#define PVC_DECODE_CMD_DESC_SIZE                                         16

#ifndef __ASSEMBLY__
/* Video Cmd List Entry */
typedef struct
{
    HW_DWORD   Ctrl;
    HW_DWORD   Flags;
    HW_DWORD   Addr;
    HW_DWORD   Pts;
} PVC_DECODE_CMD_DESC;
#endif /* __ASSEMBLY__ */


#define BSP_CMD_PREEMPT_ENABLE_REG                      (HOST_VIDEO_BASE + 0x30)
#define PVC_CMD_SET_STATUS_REG                          (HOST_VIDEO_BASE + 0x34)
#define PVC_CMD_RESET_STATUS_REG                        (HOST_VIDEO_BASE + 0x38)
#define MVP_CMD_PREEMPT_ENABLE_REG                      (HOST_VIDEO_BASE + 0x3C)
#define    MVP_CMD_ABORT_MASK                                      0x00000001
#define    MVP_CMD_ABORT_SHIFT                                            0
#define       MVP_CMD_ABORT                                          (1UL<<0)
#define    MVP_CMD_AVAILABLE_MASK                                  0x00000002
#define    MVP_CMD_AVAILABLE_SHIFT                                        1
#define       MVP_CMD_AVAILABLE                                      (1UL<<1)

#define BSP_IPC_EVENT_ENABLE_REG                        (HOST_VIDEO_BASE + 0x40)
#define PVC_IPC_EVENT_SET_STATUS_REG                    (HOST_VIDEO_BASE + 0x44)
#define PVC_IPC_EVENT_RESET_STATUS_REG                  (HOST_VIDEO_BASE + 0x48)
#define MVP_IPC_EVENT_ENABLE_REG                        (HOST_VIDEO_BASE + 0x4C)


/**********************************************/
/* Audio Module Processor (AMP) definitions   */
/**********************************************/
#define TEMPEST_AMP_MAP         (TEMPEST_BASE    + 0x040000)
#define         AMP_RAM         (TEMPEST_AMP_MAP +   0x0000)
#define         AMP_DSPIO       (TEMPEST_AMP_MAP +   0x6000)
#define         AMP_DSPSR       (TEMPEST_AMP_MAP +   0x7000)
#define         AMP_DSPSR_SIZE                        0x100
#define         AMP_BASE        (TEMPEST_AMP_MAP +   0x8000)

/* Reserved                                                    (AMP_RAM + 0x00)*/
/* Reserved                                                    (AMP_RAM + 0x04)*/
/* Reserved                                                    (AMP_RAM + 0x08)*/
/* Reserved                                                    (AMP_RAM + 0x0c)*/
#define AMP_CODEC_CONTROL_REG                                  (AMP_RAM + 0x10)
#define    AMP_CODEC_CTRL_ENABLE_MASK                              0x00000001
#define    AMP_CODEC_CTRL_ENABLE_SHIFT                                    0
#define       AMP_CODEC_CTRL_DISABLE                                 (0UL<<0)
#define       AMP_CODEC_CTRL_ENABLE                                  (1UL<<0)
#define    AMP_CODEC_CTRL_MULTI_STREAM_MASK                        0x00000002
#define    AMP_CODEC_CTRL_MULTI_STREAM_SHIFT                              1
#define       AMP_CODEC_CTRL_SINGLE_STREAM                           (0UL<<1)
#define       AMP_CODEC_CTRL_MULTI_STREAM                            (1UL<<1)
#define    AMP_CODEC_CTRL_SPDIF_MASK                               0x000000F0
#define    AMP_CODEC_CTRL_SPDIF_SHIFT                                     4
#define AMP_CODEC_STATUS_REG                                   (AMP_RAM + 0x14)
#define     AMP_CODEC_STAT_READY_MASK                               0x00000001
#define     AMP_CODEC_STAT_READY_SHIFT                                     0
#define       AMP_CODEC_STAT_RESET                                   (0UL<<0)
#define       AMP_CODEC_STAT_READY                                   (1UL<<0)
/* Reserved                                                    (AMP_RAM + 0x18)*/
#define AMP_VERSION_REG                                        (AMP_RAM + 0x1c)
#define AMP_CAPABILITIES_REG                                   (AMP_RAM + 0x20)
#define AMP_EXTENDED_CAPS_REG                                  (AMP_RAM + 0x24)
#define AMP_INTERNAL_ERROR_REG                                 (AMP_RAM + 0x28)
#define     AMP_INT_ERR_CODE_MASK                                   0x0000ffff
#define     AMP_INT_ERR_CODE_SHIFT                                           0
#define        AMP_INT_ERR_NONE                                        (0UL<<0)
#define        AMP_INT_ERR_SPURIOUS_IRQ                                (1UL<<0)
#define        AMP_INT_ERR_INCOMPAT_UCODE                              (2UL<<0)
#define        AMP_INT_ERR_WDOG_TIMEOUT                                (3UL<<0)
#define        AMP_INT_ERR_FUNC_NOT_IMPLEMENTED                        (4UL<<0)
#define        AMP_INT_ERR_BAD_FRAME_TYPE                              (5UL<<0)
#define        AMP_INT_ERR_DISPLAY_LIST_FULL                           (6UL<<0)
#define        AMP_INT_ERR_UNEXPECTED_DSP_EVENT                        (7UL<<0)
#define        AMP_INT_ERR_APP_COMMAND_BUFFER_FULL                     (8UL<<0)
#define        AMP_INT_ERR_DSP_FAILED_TO_INIT                          (9UL<<0)
#define     AMP_INT_ERR_UCODE_HALTED_MASK                           0x80000000
#define     AMP_INT_ERR_UCODE_HALTED_SHIFT                                  31
#define AMP_SYNC_LIMIT_REG                                     (AMP_RAM + 0x2c)
#define AMP_SYNC_WINDOW_REG                                    (AMP_RAM + 0x30)


#define AMP_COMMAND_INTF_DESC_REG                              (AMP_RAM + 0x34)
#define    AMP_CMD_DESC_OFFSET_MASK                                0x0000FFFF
#define    AMP_CMD_DESC_OFFSET_SHIFT                                      0
#define    AMP_CMD_DESC_SIZE_MASK                                  0x00FF0000
#define    AMP_CMD_DESC_SIZE_SHIFT                                       16
#define    AMP_CMD_DESC_COUNT_MASK                                 0xFF000000
#define    AMP_CMD_DESC_COUNT_SHIFT                                      24
/* The following definitions allow access to command buffer descriptor "registers". */
#define AMP_CMD_DESC_ADDR    (((*(LPREG)AMP_COMMAND_INTF_DESC_REG) & AMP_CMD_DESC_OFFSET_MASK) >> AMP_CMD_DESC_OFFSET_SHIFT)
#define AMP_CMD_DESC_SIZE    (((*(LPREG)AMP_COMMAND_INTF_DESC_REG) & AMP_CMD_DESC_SIZE_MASK)   >> AMP_CMD_DESC_SIZE_SHIFT)
#define AMP_CMD_WRITE_REG(x)        (AMP_RAM + AMP_CMD_DESC_ADDR + ((x)*AMP_CMD_DESC_SIZE) + 0x00)
#define AMP_CMD_READ_REG(x)         (AMP_RAM + AMP_CMD_DESC_ADDR + ((x)*AMP_CMD_DESC_SIZE) + 0x04)
#define AMP_CMD_START_REG(x)        (AMP_RAM + AMP_CMD_DESC_ADDR + ((x)*AMP_CMD_DESC_SIZE) + 0x08)
#define AMP_CMD_END_REG(x)          (AMP_RAM + AMP_CMD_DESC_ADDR + ((x)*AMP_CMD_DESC_SIZE) + 0x0c)


#define AMP_MESSAGE_INTF_DESC_REG                              (AMP_RAM + 0x38)
#define    AMP_MSG_DESC_OFFSET_MASK                                0x0000FFFF
#define    AMP_MSG_DESC_OFFSET_SHIFT                                      0
#define    AMP_MSG_DESC_SIZE_MASK                                  0x00FF0000
#define    AMP_MSG_DESC_SIZE_SHIFT                                       16
#define    AMP_MSG_DESC_COUNT_MASK                                 0xFF000000
#define    AMP_MSG_DESC_COUNT_SHIFT                                      24
/* The following definitions allow access to command buffer descriptor "registers". */
#define AMP_MSG_DESC_ADDR    (((*(LPREG)AMP_MESSAGE_INTF_DESC_REG) & AMP_MSG_DESC_OFFSET_MASK) >> AMP_MSG_DESC_OFFSET_SHIFT)
#define AMP_MSG_DESC_SIZE    (((*(LPREG)AMP_MESSAGE_INTF_DESC_REG) & AMP_MSG_DESC_SIZE_MASK)   >> AMP_MSG_DESC_SIZE_SHIFT)
#define AMP_MSG_WRITE_REG(x)        (AMP_RAM + AMP_MSG_DESC_ADDR + ((x)*AMP_MSG_DESC_SIZE) + 0x00)
#define AMP_MSG_READ_REG(x)         (AMP_RAM + AMP_MSG_DESC_ADDR + ((x)*AMP_MSG_DESC_SIZE) + 0x04)
#define AMP_MSG_START_REG(x)        (AMP_RAM + AMP_MSG_DESC_ADDR + ((x)*AMP_MSG_DESC_SIZE) + 0x08)
#define AMP_MSG_END_REG(x)          (AMP_RAM + AMP_MSG_DESC_ADDR + ((x)*AMP_MSG_DESC_SIZE) + 0x0c)


#define AMP_STREAM_TBL_DESC_REG                                 (AMP_RAM + 0x3c)
#define    AMP_STR_DESC_OFFSET_MASK                                  0x0000FFFF
#define    AMP_STR_DESC_OFFSET_SHIFT                                          0
#define    AMP_STR_DESC_SIZE_MASK                                    0x00FF0000
#define    AMP_STR_DESC_SIZE_SHIFT                                           16
#define    AMP_STR_DESC_COUNT_MASK                                   0xFF000000
#define    AMP_STR_DESC_COUNT_SHIFT                                          24
/* The following definitions allow access to stream descriptor "registers". */
#define AMP_STREAM_DESC_ADDR (((*(LPREG)AMP_STREAM_TBL_DESC_REG) & AMP_STR_DESC_OFFSET_MASK) >> AMP_STR_DESC_OFFSET_SHIFT)
#define AMP_STREAM_DESC_SIZE (((*(LPREG)AMP_STREAM_TBL_DESC_REG) & AMP_STR_DESC_SIZE_MASK)   >> AMP_STR_DESC_SIZE_SHIFT)

#define AMP_STREAM_CTRL_REG(x)                        (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x00)
#define    AMP_STREAM_CTRL_RUN_MASK                                   0x00000001
#define    AMP_STREAM_CTRL_RUN_SHIFT                                          0
#define       AMP_STREAM_CTRL_RUN_DISABLE                               (0UL<<0)
#define       AMP_STREAM_CTRL_RUN_ENABLE                                (1UL<<0)
#define    AMP_STREAM_CTRL_PAUSE_MASK                                 0x00000002
#define    AMP_STREAM_CTRL_PAUSE_SHIFT                                        1
#define       AMP_STREAM_CTRL_RUN                                       (0UL<<1)
#define       AMP_STREAM_CTRL_PAUSE                                     (1UL<<1)
#define    AMP_STREAM_CTRL_SYNC_MASK                                  0x00000004
#define    AMP_STREAM_CTRL_SYNC_SHIFT                                         2
#define       AMP_STREAM_CTRL_SYNC_DISABLE                              (0UL<<2)
#define       AMP_STREAM_CTRL_SYNC_ENABLE                               (1UL<<2)
#define    AMP_STREAM_CTRL_ENCODE_MASK                                0x00000008
#define    AMP_STREAM_CTRL_ENCODE_SHIFT                                       3
#define       AMP_STREAM_CTRL_ENCODE_DISABLE                            (0UL<<3)
#define       AMP_STREAM_CTRL_ENCODE_ENABLE                             (1UL<<3)
#define    AMP_STREAM_CTRL_SEND_TO_APP_MASK                           0x00000010
#define    AMP_STREAM_CTRL_SEND_TO_APP_SHIFT                                  4
#define       AMP_STREAM_CTRL_SEND_TO_APP_DISABLE                       (0UL<<4)
#define       AMP_STREAM_CTRL_SEND_TO_APP_ENABLE                        (1UL<<4)
#define    AMP_STREAM_CTRL_ANC_DATA_ENABLE_MASK                       0x00000020
#define    AMP_STREAM_CTRL_ANC_DATA_ENABLE_SHIFT                              5
#define       AMP_STREAM_CTRL_ANC_DATA_DISABLE                          (0UL<<5)
#define       AMP_STREAM_CTRL_ANC_DATA_ENABLE                           (1UL<<5)
#define    AMP_STREAM_CTRL_SKIP_MASK                                  0x00000040
#define    AMP_STREAM_CTRL_SKIP_SHIFT                                         6
#define       AMP_STREAM_CTRL_SKIP_DISABLE                              (0UL<<6)
#define       AMP_STREAM_CTRL_SKIP_ENABLE                               (1UL<<6)
#define    AMP_STREAM_CTRL_TS_FMT_MASK                                0x00000080
#define    AMP_STREAM_CTRL_TS_FMT_SHIFT                                       7
#define       AMP_STREAM_CTRL_TS_FMT_DVB                                (0UL<<7)
#define       AMP_STREAM_CTRL_TS_FMT_DSS                                (1UL<<7)
#define    AMP_STREAM_CTRL_PASSTHROUGH_MASK                           0x00000100
#define    AMP_STREAM_CTRL_PASSTHROUGH_SHIFT                                  8
#define       AMP_STREAM_CTRL_PASSTHROUGH_DISABLE                       (0UL<<8)
#define       AMP_STREAM_CTRL_PASSTHROUGH_ENABLE                        (1UL<<8)
#define    AMP_STREAM_CTRL_DECODE_MASK                                0x00000200
#define    AMP_STREAM_CTRL_DECODE_SHIFT                                       9
#define       AMP_STREAM_CTRL_DECODE_DISABLE                            (0UL<<9)
#define       AMP_STREAM_CTRL_DECODE_ENABLE                             (1UL<<9)
#define    AMP_STREAM_CTRL_IMMED_CONTEXT_CHANGE_MASK                  0x00000400
#define    AMP_STREAM_CTRL_IMMED_CONTEXT_CHANGE_SHIFT                        10
#define        AMP_STREAM_CTRL_IMMED_CONTEXT_CHANGE_DISABLE            (0UL<<10)
#define        AMP_STREAM_CTRL_IMMED_CONTEXT_CHANGE_ENABLE             (1UL<<10)
/*         AMP_STREAM_CTRL_RESERVED                                     11    */
#define    AMP_STREAM_CTRL_TYPE_MASK                                 0x0000F000
#define    AMP_STREAM_CTRL_TYPE_SHIFT                                        12
#define       AMP_STREAM_CTRL_TYPE_DD                                  (0UL<<12)
#define       AMP_STREAM_CTRL_TYPE_DOLBY_DIGITAL                       (0UL<<12)
#define       AMP_STREAM_CTRL_TYPE_MPEG                                (1UL<<12)
#define       AMP_STREAM_CTRL_TYPE_MP3                                 (2UL<<12)
#define       AMP_STREAM_CTRL_TYPE_AAC                                 (3UL<<12)
#define       AMP_STREAM_CTRL_TYPE_AAC_PLUS                            (4UL<<12)
#define    AMP_STREAM_CTRL_KARAOKE_VOCAL_MASK                        0x00030000
#define    AMP_STREAM_CTRL_KARAOKE_VOCAL_SHIFT                               16
#define       AMP_STREAM_CTRL_KARAOKE_NOVOCAL                          (0UL<<16)
#define       AMP_STREAM_CTRL_KARAOKE_LEFTVOCAL                        (1UL<<16)
#define       AMP_STREAM_CTRL_KARAOKE_RIGHTVOCAL                       (2UL<<16)
#define       AMP_STREAM_CTRL_KARAOKE_BOTHVOCAL                        (3UL<<16)
#define    AMP_STREAM_CTRL_DOWNMIX_MASK                              0x00040000
#define    AMP_STREAM_CTRL_DOWNMIX_SHIFT                                     18
#define       AMP_STREAM_CTRL_DOWNMIX_DISABLE                          (0UL<<18)
#define       AMP_STREAM_CTRL_DOWNMIX_ENABLE                           (1UL<<18)
#define    AMP_STREAM_CTRL_DIALNORM_MASK                             0x00080000
#define    AMP_STREAM_CTRL_DIALNORM_SHIFT                                    19
#define       AMP_STREAM_CTRL_DIALNORM_ENABLE                          (0UL<<19)
#define       AMP_STREAM_CTRL_DIALNORM_DISABLE                         (1UL<<19)
#define    AMP_STREAM_CTRL_HIGHLEVEL_DYNRNG_MASK                     0x00100000
#define    AMP_STREAM_CTRL_HIGHLEVEL_DYNRNG_SHIFT                            20
#define       AMP_STREAM_CTRL_HIGHLEVEL_DYNRNG_ENABLE                  (0UL<<20)
#define       AMP_STREAM_CTRL_HIGHLEVEL_DYNRNG_DISABLE                 (1UL<<20)
#define    AMP_STREAM_CTRL_LOWLEVEL_DYNRNG_MASK                      0x00200000
#define    AMP_STREAM_CTRL_LOWLEVEL_DYNRNG_SHIFT                             21
#define       AMP_STREAM_CTRL_LOWLEVEL_DYNRNG_ENABLE                   (0UL<<21)
#define       AMP_STREAM_CTRL_LOWLEVEL_DYNRNG_DISABLE                  (1UL<<21)
#define    AMP_STREAM_CTRL_RF_MODE_MASK                              0x00400000
#define    AMP_STREAM_CTRL_RF_MODE_SHIFT                                     22
#define       AMP_STREAM_CTRL_RF_MODE_DISABLE                          (0UL<<22)
#define       AMP_STREAM_CTRL_RF_MODE_ENABLE                           (1UL<<22)
#define    AMP_STREAM_CTRL_DOWNMIX_MODE_MASK                         0x00800000
#define    AMP_STREAM_CTRL_DOWNMIX_MODE_SHIFT                                23
#define       AMP_STREAM_CTRL_DOWNMIX_LORO                             (0UL<<23)
#define       AMP_STREAM_CTRL_DOWNMIX_LTRT                             (1UL<<23)
#define    AMP_STREAM_CTRL_CHANNEL_SELECT_MASK                       0x07000000
#define    AMP_STREAM_CTRL_CHANNEL_SELECT_SHIFT                              24
#define       AMP_STREAM_CTRL_CHAN_SEL_LR                              (0UL<<24)
#define       AMP_STREAM_CTRL_CHAN_SEL_SLSR                            (1UL<<24)
#define       AMP_STREAM_CTRL_CHAN_SEL_CLFE                            (2UL<<24)
#define    AMP_STREAM_CTRL_KARAOKE_MODE_MASK                         0x08000000
#define    AMP_STREAM_CTRL_KARAOKE_MODE_SHIFT                                27
#define       AMP_STREAM_CTRL_KARAOKE_AWARE                            (0UL<<27)
#define       AMP_STREAM_CTRL_KARAOKE_CAPABLE                          (1UL<<27)
/*            AMP_STREAM_CTRL_RESERVED                                  29:28 */
#define    AMP_STREAM_CTRL_DUAL_MONO_MASK                            0xC0000000
#define    AMP_STREAM_CTRL_DUAL_MONO_SHIFT                                   30
#define       AMP_STREAM_CTRL_DUAL_MONO_NORMAL                         (0UL<<30)
#define       AMP_STREAM_CTRL_DUAL_MONO_DUPL                           (1UL<<30)
#define       AMP_STREAM_CTRL_DUAL_MONO_DUPR                           (2UL<<30)
#define       AMP_STREAM_CTRL_DUAL_MONO_MIXEDMONO                      (3UL<<30)

#define AMP_STREAM_BUF_INDICES_REG(x)   (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x04)
#define    AMP_STREAM_BUF_ES_MASK                                    0x000000FF
#define    AMP_STREAM_BUF_ES_SHIFT                                            0
#define    AMP_STREAM_BUF_ANC_DATA_MASK                              0x0000FF00
#define    AMP_STREAM_BUF_ANC_DATA_SHIFT                                      8
#define    AMP_STREAM_BUF_STC_MASK                                   0x00030000
#define    AMP_STREAM_BUF_STC_SHIFT                                          16
/*         AMP_STREAM_BUF_RESERVED                                      31:18 */

#define AMP_STREAM_APP_INDICES_REG(x)          (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x08)
#define AMP_STREAM_STATUS_REG(x)               (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x0c)
#define    AMP_STREAM_STATUS_BUSY_MASK                                0x00000001
#define    AMP_STREAM_STATUS_HDR_VALID_MASK                           0x00000002
#define    AMP_STREAM_STATUS_SYNC_MASK                                0x00000004
#define    AMP_STREAM_STATUS_BITSTREAM_SYNC_MASK                      0x00000008

#define AMP_STREAM_ERROR_REG(x)                (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x0e)
#define AMP_STREAM_SKIP_REPEAT_REG(x)          (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x10)
#define AMP_STREAM_MSG_FILTER_REG(x)           (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x14)
#define AMP_STREAM_EX_MSG_FILTER_REG(x)        (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x18)
#define AMP_STREAM_PTS_DTS_OFFSET_REG(x)       (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x1c)
#define AMP_STREAM_TIMEOUT_REG(x)              (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x20)
#define AMP_STREAM_ES_LOW_WATERMARK_REG(x)     (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x24)
#define AMP_STREAM_HEADER0_REG(x)              (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x28)
#define AMP_STREAM_HEADER1_REG(x)              (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x2c)
#define AMP_STREAM_HEADER2_REG(x)              (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x30)
#define AMP_STREAM_HEADER3_REG(x)              (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x34)
#define AMP_STREAM_TEMP_DATA_ADDR_REG(x)       (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x38)
#define AMP_STREAM_PTS_DELAY_REG(x)            (AMP_RAM + AMP_STREAM_DESC_ADDR + ((x)*AMP_STREAM_DESC_SIZE) + 0x3c)

#ifndef __ASSEMBLY__
typedef struct
{
         HW_DWORD  uControl;
         HW_DWORD  uBufferIndices;
         HW_DWORD  uAPPIndices;
   const HW_DWORD  uStatus;
   const HW_DWORD  uErrors;
   const HW_DWORD  uSkipCount;
   const HW_DWORD  uRepeatCount;
         HW_DWORD  uMessageFilter;
         HW_DWORD  uExtMessageFilter;
         HW_DWORD  uPTSDTSOffset;
         HW_DWORD  uBitstreamTimeout;
         HW_DWORD  uESBufferLowWatermark;
   const HW_DWORD  uBitstreamHeader[4];
         HW_DWORD  uTempDataAddress;
   const HW_DWORD  uIntPTSDelay;
} AMP_STREAM_DESC;
#endif /* __ASSEMBLY__ */


#define AMP_DSP_UCODE_TBL_DESC_REG                              (AMP_RAM + 0x40)
#define    AMP_DSP_UCODE_DESC_OFFSET_MASK                            0x0000FFFF
#define    AMP_DSP_UCODE_DESC_OFFSET_SHIFT                                    0
#define    AMP_DSP_UCODE_DESC_SIZE_MASK                              0x00FF0000
#define    AMP_DSP_UCODE_DESC_SIZE_SHIFT                                     16
#define    AMP_DSP_UCODE_DESC_COUNT_MASK                             0xFF000000
#define    AMP_DSP_UCODE_DESC_COUNT_SHIFT                                    24

/* The following definitions allow access to dsp ucode descriptor "registers". */
#define AMP_DSP_UCODE_DESC_ADDR (((*(LPREG)AMP_DSP_UCODE_TBL_DESC_REG) & AMP_DSP_UCODE_DESC_OFFSET_MASK) >> AMP_DSP_UCODE_DESC_OFFSET_SHIFT)
#define AMP_DSP_UCODE_DESC_SIZE (((*(LPREG)AMP_DSP_UCODE_TBL_DESC_REG) & AMP_DSP_UCODE_DESC_SIZE_MASK)   >> AMP_DSP_UCODE_DESC_SIZE_SHIFT)

#define AMP_DSP_UCODE_DESCS(x)  (AMP_DSP_UCODE_DESC *)(AMP_RAM + AMP_DSP_UCODE_DESC_ADDR + ((x)*AMP_DSP_UCODE_DESC_SIZE))
#define AMP_DSP_UCODE_CONTROL_REG(x)                (AMP_RAM + AMP_DSP_UCODE_DESC_ADDR + ((x)*AMP_DSP_UCODE_DESC_SIZE) + 0x00)
#define    AMP_DSP_UCODE_CTRL_DEBUG_MASK                             0x00000001
#define    AMP_DSP_UCODE_CTRL_DEBUG_SHIFT                                     0
#define       AMP_DSP_UCODE_CTRL_DEBUG_DISABLE                          (0UL<<0)
#define       AMP_DSP_UCODE_CTRL_DEBUG_CAP                              (1UL<<0)

#define    AMP_DSP_UCODE_CTRL_DD_DEC_MASK                            0x00000002
#define    AMP_DSP_UCODE_CTRL_DD_DEC_SHIFT                                    1
#define       AMP_DSP_UCODE_CTRL_DD_DEC_DISABLE                         (0UL<<1)
#define       AMP_DSP_UCODE_CTRL_DD_DEC_CAP                             (1UL<<1)

#define    AMP_DSP_UCODE_CTRL_DD_ENC_MASK                            0x00000004
#define    AMP_DSP_UCODE_CTRL_DD_ENC_SHIFT                                    2
#define       AMP_DSP_UCODE_CTRL_DD_ENC_DISABLE                         (0UL<<2)
#define       AMP_DSP_UCODE_CTRL_DD_ENC_CAP                             (1UL<<2)
#define    AMP_DSP_UCODE_CTRL_DD_PT_MASK                             0x00000008
#define    AMP_DSP_UCODE_CTRL_DD_PT_SHIFT                                     3
#define       AMP_DSP_UCODE_CTRL_DD_PT_DISABLE                          (0UL<<3)
#define       AMP_DSP_UCODE_CTRL_DD_PT_CAP                              (1UL<<3)
#define    AMP_DSP_UCODE_CTRL_MPG_DEC_MASK                           0x00000010
#define    AMP_DSP_UCODE_CTRL_MPG_DEC_SHIFT                                   4
#define       AMP_DSP_UCODE_CTRL_MPG_DEC_DISABLE                        (0UL<<4)
#define       AMP_DSP_UCODE_CTRL_MPG_DEC_CAP                            (1UL<<4)
#define    AMP_DSP_UCODE_CTRL_MPG_ENC_MASK                           0x00000020
#define    AMP_DSP_UCODE_CTRL_MPG_ENC_SHIFT                                   5
#define       AMP_DSP_UCODE_CTRL_MPG_ENC_DISABLE                        (0UL<<5)
#define       AMP_DSP_UCODE_CTRL_MPG_ENC_CAP                            (1UL<<5)
#define    AMP_DSP_UCODE_CTRL_MPG_PT_MASK                            0x00000040
#define    AMP_DSP_UCODE_CTRL_MPG_PT_SHIFT                                    6
#define       AMP_DSP_UCODE_CTRL_MPG_PT_DISABLE                         (0UL<<6)
#define       AMP_DSP_UCODE_CTRL_MPG_PT_CAP                             (1UL<<6)
#define    AMP_DSP_UCODE_CTRL_MP3_DEC_MASK                           0x00000080
#define    AMP_DSP_UCODE_CTRL_MP3_DEC_SHIFT                                   7
#define       AMP_DSP_UCODE_CTRL_MP3_DEC_DISABLE                        (0UL<<7)
#define       AMP_DSP_UCODE_CTRL_MP3_DEC_CAP                            (1UL<<7)
#define    AMP_DSP_UCODE_CTRL_MP3_ENC_MASK                           0x00000100
#define    AMP_DSP_UCODE_CTRL_MP3_ENC_SHIFT                                   8
#define       AMP_DSP_UCODE_CTRL_MP3_ENC_DISABLE                        (0UL<<8)
#define       AMP_DSP_UCODE_CTRL_MP3_ENC_CAP                            (1UL<<8)
#define    AMP_DSP_UCODE_CTRL_MP3_PT_MASK                            0x00000200
#define    AMP_DSP_UCODE_CTRL_MP3_PT_SHIFT                                    9
#define       AMP_DSP_UCODE_CTRL_MP3_PT_DISABLE                         (0UL<<9)
#define       AMP_DSP_UCODE_CTRL_MP3_PT_CAP                             (1UL<<9)
#define    AMP_DSP_UCODE_CTRL_AAC_DEC_MASK                          0x000000400
#define    AMP_DSP_UCODE_CTRL_AAC_DEC_SHIFT                                  10
#define       AMP_DSP_UCODE_CTRL_AAC_DEC_DISABLE                       (0UL<<10)
#define       AMP_DSP_UCODE_CTRL_AAC_DEC_CAP                           (1UL<<10)
#define    AMP_DSP_UCODE_CTRL_AAC_ENC_MASK                           0x00000800
#define    AMP_DSP_UCODE_CTRL_AAC_ENC_SHIFT                                  11
#define       AMP_DSP_UCODE_CTRL_AAC_ENC_DISABLE                       (0UL<<11)
#define       AMP_DSP_UCODE_CTRL_AAC_ENC_CAP                           (1UL<<11)
#define    AMP_DSP_UCODE_CTRL_AAC_PT_MASK                            0x00001000
#define    AMP_DSP_UCODE_CTRL_AAC_PT_SHIFT                                   12
#define       AMP_DSP_UCODE_CTRL_AAC_PT_DISABLE                        (0UL<<12)
#define       AMP_DSP_UCODE_CTRL_AAC_PT_CAP                            (1UL<<12)
/* reserved [31:13] */

#define AMP_DSP_UCODE_SYS_MEM_ADDRESS_REG(x)   (AMP_RAM + AMP_DSP_UCODE_DESC_ADDR + ((x)*AMP_DSP_UCODE_DESC_SIZE) + 0x04)
#define AMP_DSP_UCODE_SIZE_REG(x)              (AMP_RAM + AMP_DSP_UCODE_DESC_ADDR + ((x)*AMP_DSP_UCODE_DESC_SIZE) + 0x08)
#define AMP_DSP_UCODE_OFFSET_REG(x)            (AMP_RAM + AMP_DSP_UCODE_DESC_ADDR + ((x)*AMP_DSP_UCODE_DESC_SIZE) + 0x0c)
#define AMP_DSP_UCODE_CONSTANTS_ADDRESS_REG(x) (AMP_RAM + AMP_DSP_UCODE_DESC_ADDR + ((x)*AMP_DSP_UCODE_DESC_SIZE) + 0x10)

#ifndef __ASSEMBLY__
typedef struct
{
         HW_DWORD  uControl;
         HW_DWORD  uSystemMemoryAddress;
         HW_DWORD  uSize;
         HW_DWORD  uDSPAddress;
         HW_DWORD  uConstantDataAddress;
} AMP_DSP_UCODE_DESC;
#endif /* __ASSEMBLY__ */

#define AMP_DISPLAY_LIST_TBL_DESC_REG                           (AMP_RAM + 0x44)
#define AMP_HEAP_USAGE_TBL_DESC_REG                             (AMP_RAM + 0x48)
#define    AMP_HEAP_DESC_OFFSET_MASK                                 0x0000FFFF
#define    AMP_HEAP_DESC_OFFSET_SHIFT                                         0
#define    AMP_HEAP_DESC_SIZE_MASK                                   0x00FF0000
#define    AMP_HEAP_DESC_SIZE_SHIFT                                          16
#define    AMP_HEAP_DESC_COUNT_MASK                                  0xFF000000
#define    AMP_HEAP_DESC_COUNT_SHIFT                                         24

/* The following definitions allow access to heap descriptor "registers". */
#define AMP_HEAP_DESC_ADDR (((*(LPREG)AMP_HEAP_USAGE_TBL_DESC_REG) & AMP_HEAP_DESC_OFFSET_MASK) >> AMP_HEAP_DESC_OFFSET_SHIFT)
#define AMP_HEAP_DESC_SIZE (((*(LPREG)AMP_HEAP_USAGE_TBL_DESC_REG) & AMP_HEAP_DESC_SIZE_MASK) >> AMP_HEAP_DESC_SIZE_SHIFT)

 /* could also use sizeof(AMP_HEAP_USAGE_DESC); */
#define AMP_HEAP_DESCS(x)   (AMP_HEAP_USAGE_DESC *)(AMP_RAM + AMP_HEAP_DESC_ADDR + ((x)*AMP_HEAP_DESC_SIZE))
#define AMP_HEAP_PCM_BUFFER_SIZE_REG(x)  (AMP_RAM + AMP_HEAP_DESC_ADDR + ((x)*AMP_HEAP_DESC_SIZE) + 0x00)
#define AMP_HEAP_TEMP_DATA_SIZE_REG(x)   (AMP_RAM + AMP_HEAP_DESC_ADDR + ((x)*AMP_HEAP_DESC_SIZE) + 0x04)

#ifndef __ASSEMBLY__
typedef struct
{
         HW_DWORD  uPcmBufSize;
         HW_DWORD  uTempDataSize;
} AMP_HEAP_DESC;
#endif /* __ASSEMBLY__ */

/************************************/
/* AMP DSP I/O Register definitions */
/************************************/
/* Control Registers */
#define AMP_DIO_FRAME_CMD                                       (AMP_DSPIO+0x00)
#define AMP_DIO_FRAME_TYPE                                      (AMP_DSPIO+0x04)
#define AMP_DIO_BST_PTR                                         (AMP_DSPIO+0x08)
#define AMP_DIO_DSPAMPISR                                       (AMP_DSPIO+0x10)
#define AMP_DIO_DSPAMPMASK                                      (AMP_DSPIO+0x14)
#define AMP_DIO_DSPAMPMSG                                       (AMP_DSPIO+0x18)
#define AMP_DIO_HOST_CTRL1                                      (AMP_DSPIO+0x20)
#define AMP_DIO_HW_CTRL                                         (AMP_DSPIO+0x24)
#define    AMP_DIO_HW_CTRL_UCODE_VALID_MASK                          0x00000001
#define    AMP_DIO_HW_CTRL_UCODE_VALID_SHIFT                                  0
#define       AMP_DIO_HW_CTRL_UCODE_NOT_VALID                           (0UL<<0)
#define       AMP_DIO_HW_CTRL_UCODE_VALID                               (1UL<<0)
#define AMP_DIO_SYNC_COUNT                                      (AMP_DSPIO+0x28)
#define AMP_DIO_SYNC_BST_PTR                                    (AMP_DSPIO+0x2C)
/* Memory Interface Registers */
#define AMP_DIO_MIB_EXT_ADDR                                    (AMP_DSPIO+0x30)
#define AMP_DIO_MIB_INT_ADDR                                    (AMP_DSPIO+0x34)
#define AMP_DIO_MIB_CMD                                         (AMP_DSPIO+0x38)
#define AMP_DIO_MIB_DBUF_CTRL                                   (AMP_DSPIO+0x3C)
/* BItstream Info Registers */
#define AMP_DIO_FSCOD                                           (AMP_DSPIO+0x40)
#define AMP_DIO_DEEMP                                           (AMP_DSPIO+0x44)
#define AMP_DIO_FRMSZ                                           (AMP_DSPIO+0x48)
#define AMP_DIO_BSMOD                                           (AMP_DSPIO+0x4C)
#define AMP_DIO_COPY                                            (AMP_DSPIO+0x50)
#define AMP_DIO_OCM                                             (AMP_DSPIO+0x54)
#define AMP_DIO_BSI_INFO                                        (AMP_DSPIO+0x60)
#define AMP_DIO_MPEG_HEADER                                     (AMP_DSPIO+0x64)
/* Miscellaneous Registers */
#define AMP_DIO_CRCCTRL                                         (AMP_DSPIO+0x70)
#define AMP_DIO_ABSMOD                                          (AMP_DSPIO+0x74)
#define AMP_DIO_MIB_BIO                                         (AMP_DSPIO+0x80)
/* Microcode Access Registers */
#define AMP_DIO_UC_ADDR                                         (AMP_DSPIO+0x90)
#define AMP_DIO_UC_DATA                                         (AMP_DSPIO+0x94)

/*************************************************/
/* AMP Host/Audio Interface Register definitions */
/*************************************************/
/* AMP Control Register */
#define AMP_HIF_CTRL_REG                                         (AMP_BASE+0x00)
#define    AMP_CTRL_ENABLE_MASK                                      0x00000001
#define    AMP_CTRL_ENABLE_SHIFT                                              0
#define       AMP_CTRL_DISABLE                                          (0UL<<0)
#define       AMP_CTRL_ENABLE                                           (1UL<<0)
#define    AMP_CTRL_RUN_MASK                                         0x00000002
#define    AMP_CTRL_RUN_SHIFT                                                 1
#define       AMP_CTRL_RESET                                            (0UL<<1)
#define       AMP_CTRL_RUN                                              (1UL<<1)
#define    AMP_CTRL_BREAKPNT_MASK                                    0x00000008
#define    AMP_CTRL_BREAKPNT_SHIFT                                            3
#define       AMP_CTRL_BREAKPNT_DISABLE                                 (0UL<<3)
#define       AMP_CTRL_BREAKPNT_ENABLE                                  (1UL<<3)
#define    AMP_CTRL_LOWPOW_CLK_DIV_MASK                              0x000000F0
#define    AMP_CTRL_LOWPOW_CLK_DIV_SHIFT                                      4

/* AMP status register */
#define AMP_HIF_STATUS_REG                                       (AMP_BASE+0x04)
#define    AMP_STATUS_MASK                                           0x00000001
#define    AMP_STATUS_SHIFT                                                   0
#define       AMP_STATUS_RESET                                          (0UL<<0)
#define       AMP_STATUS_READY                                          (1UL<<0)

#define AMP_HIF_MC_INTF_CTL_REG                                  (AMP_BASE+0x08)
/* Reserved */

/* AMP HOST Interupt Enable Register (Enables H/W interrupts to the HOST) */ 
#define AMP_HIF_INTR_ENABLE_REG                                  (AMP_BASE+0x10)
/* AMP HOST Interupt Status Register */
#define AMP_HIF_INTR_STATUS_REG                                  (AMP_BASE+0x14)
#define    AMP_INT_EXCEPT_MASK                                       0x00000001
#define    AMP_INT_EXCEPT_SHIFT                                              0
#define       AMP_INT_PROC_EXCEPT                                      (1UL<<0)
#define    AMP_INT_DSP_EVENT_MASK                                    0x00000002
#define    AMP_INT_DSP_EVENT_SHIFT                                           1
#define       AMP_INT_DSP_EVENT                                        (1UL<<1)
#define    AMP_INT_CCP_BUS_ERR_MASK                                  0x00000004
#define    AMP_INT_CCP_BUS_ERR_SHIFT                                         2
#define       AMP_INT_CCP_BUS_ERR                                      (1UL<<2)
#define    AMP_INT_SCP_SBM_BUS_ERR_MASK                              0x00000008
#define    AMP_INT_SCP_SBM_BUS_ERR_SHIFT                                     3
#define       AMP_INT_SCP_SBM_BUS_ERR                                  (1UL<<3)
/* Reserved                                                             [6:4] */
#define    AMP_INT_UCODE_INT_MASK                                    0x00000080
#define    AMP_INT_UCODE_INT_SHIFT                                           7
#define       AMP_INT_UCODE_INT                                        (1UL<<7)

/* AMP Microcode Interrupt Enable Register */
#define AMP_HIF_UCODE_INTR_ENABLE_REG                            (AMP_BASE+0x20)
/* AMP Microcode Interrupt Reset Status Register */  
#define AMP_HIF_UCODE_INTR_RESET_STATUS_REG                      (AMP_BASE+0x24)
/* AMP Microcode Interrupt Set Status Register */ 
#define AMP_HIF_UCODE_INTR_SET_STATUS_REG                        (AMP_BASE+0x28)
#define    AMP_UINT_READY_MASK                                       0x00000001
#define    AMP_UINT_READY_SHIFT                                              0
#define       AMP_UINT_READY                                           (1UL<<0)
#define    AMP_UINT_BRKPT_MASK                                       0x00000002
#define    AMP_UINT_BRKPT_SHIFT                                              1
#define       AMP_UINT_BRKPT                                           (1UL<<1)
#define    AMP_UINT_INTERNAL_ERR_MASK                                0x00000004
#define    AMP_UINT_INTERNAL_ERR_SHIFT                                       2
#define       AMP_UINT_INTERNAL_ERR                                    (1UL<<2)
#define    AMP_UINT_TEST_COMPLETE_MASK                               0x00000008
#define    AMP_UINT_TEST_COMPLETE_SHIFT                                      3
#define       AMP_UINT_TEST_COMPLETE                                   (1UL<<3)
#define    AMP_UINT_CMD_ACCEPTED_MASK                                0x00000010
#define    AMP_UINT_CMD_ACCEPTED_SHIFT                                       4
#define       AMP_UINT_CMD_ACCEPTED                                    (1UL<<4)
#define    AMP_UINT_CMD_BUF_EMPTY_MASK                               0x00000020
#define    AMP_UINT_CMD_BUF_EMPTY_SHIFT                                      5
#define       AMP_UINT_CMD_BUF_EMPTY                                   (1UL<<5)
#define    AMP_UINT_MSG_READY_MASK                                   0x00000040
#define    AMP_UINT_MSG_READY_SHIFT                                          6
#define       AMP_UINT_MSG_READY                                       (1UL<<6)
#define    AMP_UINT_MSG_BUF_OFLOW_MASK                               0x00000080
#define    AMP_UINT_MSG_BUF_OFLOW_SHIFT                                      7
#define       AMP_UINT_MSG_BUF_OFLOW                                   (1UL<<7)
#define    AMP_UINT_CODEC_ENABLED_MASK                               0x00000100
#define    AMP_UINT_CODEC_ENABLED_SHIFT                                      8
#define       AMP_UINT_CODEC_ENABLED                                   (1UL<<8)
#define    AMP_UINT_CODEC_DISABLED_MASK                              0x00000200
#define    AMP_UINT_CODEC_DISABLED_SHIFT                                     9
#define       AMP_UINT_CODEC_DISABLED                                  (1UL<<9)


/* AMP Command Preempt Enable Register */ 
#define AMP_HIF_CMD_PREEMPT_ENABLE_REG                           (AMP_BASE+0x30)
/* AMP Command Set Status Register */
#define AMP_HIF_CMD_SET_STATUS_REG                               (AMP_BASE+0x34)
/* AMP Command Reset Status Register */
#define AMP_HIF_CMD_RESET_STATUS_REG                             (AMP_BASE+0x38)
#define    AMP_CMD_AVAILABLE_MASK                                    0x00000002
#define       AMP_CMD_AVAILABLE                                        (1UL<<1)

/* Inter processor Communication (IPC) Registers: Not used by Host */
#define AMP_HIF_IPC_EVENT_ENABLE_REG                             (AMP_BASE+0x40)
#define AMP_HIF_IPC_EVENT_SET_STATUS_REG                         (AMP_BASE+0x44)
#define AMP_HIF_IPC_EVENT_RESET_STATUS_REG                       (AMP_BASE+0x48)
/**************************************************/
/* END Audio Module Processor (AMP) definitions   */
/**************************************************/


/****************************************************/
/* Audio Presentation Processor (APP) definitions   */
/****************************************************/
#define TEMPEST_APP_MAP        (TEMPEST_BASE + 0x050000)
#define    APP_RAM                (TEMPEST_APP_MAP + 0x0000)
#define    APP_AUD_IO             (TEMPEST_APP_MAP + 0x7000)
#define    APP_BASE               (TEMPEST_APP_MAP + 0x8000)

/*       Reserved                                           (APP_RAM + 0x00) */
/*       Reserved                                           (APP_RAM + 0x04) */
/*       Reserved                                           (APP_RAM + 0x08) */
/*       Reserved                                           (APP_RAM + 0x0c) */

#define  APP_CONTROL_REG                                    (APP_RAM + 0x10)

#define     APP_CTRL_ENABLE_MASK                               0x00000001
#define     APP_CTRL_ENABLE_SHIFT                                       0
#define        APP_CTRL_DISABLE                                   (0UL<<0)
#define        APP_CTRL_ENABLE                                    (1UL<<0)
#define     APP_CTRL_RAMP_ENABLE_MASK                          0x00000002
#define     APP_CTRL_RAMP_ENABLE_SHIFT                                  1
#define        APP_CTRL_RAMP_DISABLE                              (0UL<<1)
#define        APP_CTRL_RAMP_ENABLE                               (1UL<<1)

#define  APP_STATUS_REG                                     (APP_RAM + 0x14)
#define     APP_STAT_READY_MASK                                0x00000001
#define     APP_STAT_READY_SHIFT                                        0
#define        APP_STAT_RESET                                     (0UL<<0)
#define        APP_STAT_READY                                     (1UL<<0)
/*       Reserved                                           (APP_RAM + 0x18) */
#define  APP_VERSION_REG                                    (APP_RAM + 0x1c)
#define     APP_VER_REV_MASK                                   0x0000000f
#define     APP_VER_REV_SHIFT                                           0
#define     APP_VER_MINOR_MASK                                 0x000000f0
#define     APP_VER_MINOR_SHIFT                                         4
#define     APP_VER_MAJOR_MASK                                 0x0000ff00
#define     APP_VER_MAJOR_SHIFT                                         8

#define     APP_VER_CHIP_REQ_MASK                              0x000f0000
#define     APP_VER_CHIP_REQ_SHIFT                                     16
#define        APP_VER_CHIP_UNSPECIFIED                          (0UL<<16)
#define        APP_VER_CHIP_TRINITY_A                            (1UL<<16)
#define        APP_VER_CHIP_TRINITY_B                            (2UL<<16)
#define     APP_TYPE_CHIP_REQ_MASK                             0x00f00000
#define     APP_TYPE_CHIP_REQ_SHIFT                                    20
#define        APP_TYPE_CHIP_UNSPECIFIED                         (0UL<<20)
#define        APP_TYPE_CHIP_TRINITY                             (1UL<<20)
#define     APP_VER_UCODE_TYPE_MASK                            0xff000000     
#define     APP_VER_UCODE_TYPE_SHIFT                                    24
#define        APP_VER_UCODE_STANDARD                             (0UL<<24)
#define  APP_CAPABILITIES_REG                               (APP_RAM + 0x20)

#define     APP_CAPS_BREAKPOINT_HANDLER_MASK                   0x80000000
#define     APP_CAPS_BREAKPOINT_HANDLER_SHIFT                          31
#define     APP_CAPS_PORT_ATTENUATION_MASK                     0x00000010
#define     APP_CAPS_PORT_ATTENUATION_SHIFT                             4
#define     APP_CAPS_PLAY_SRC_MASK                             0x00000008
#define     APP_CAPS_PLAY_SRC_SHIFT                                     3
#define     APP_CAPS_REC_MASK                                  0x00000004
#define     APP_CAPS_REC_SHIFT                                          2
#define     APP_CAPS_PLAY_MASK                                 0x00000002
#define     APP_CAPS_PLAY_SHIFT                                         1
#define     APP_CAPS_DEBUG_MASK                                0x00000001
#define     APP_CAPS_DEBUG_SHIFT                                        0
#define  APP_EXTENDED_CAPS_REG                              (APP_RAM + 0x24)
#define  APP_INTERNAL_ERROR_REG                             (APP_RAM + 0x28)
#define     APP_INT_ERR_CODE_MASK                              0x0000ffff
#define     APP_INT_ERR_CODE_SHIFT                                      0
#define        APP_INT_ERR_NONE                                   (1UL<<0)
#define        APP_INT_ERR_SPURIOUS_IRQ                           (2UL<<0)
#define        APP_INT_ERR_INCOMPAT_UCODE                         (3UL<<0)
#define        APP_INT_ERR_WDOG_TIMEOUT                           (4UL<<0)
#define        APP_INT_ERR_FUNC_NOT_IMPLEMENTED                   (5UL<<0)
#define        APP_INT_ERR_PORT_FIFO_FLOW                         (6UL<<0)
#define     APP_INT_ERR_UCODE_HALTED_MASK                      0x80000000
#define     APP_INT_ERR_UCODE_HALTED_SHIFT                              31

#define  APP_MESSAGE_FILTER_REG                             (APP_RAM + 0x2c)
#define  APP_COMMAND_INTF_DESC_REG                          (APP_RAM + 0x30)
#define     APP_CMD_DESC_OFFSET_MASK                           0x0000ffff
#define     APP_CMD_DESC_OFFSET_SHIFT                                   0
#define     APP_CMD_DESC_SIZE_MASK                             0x00ff0000
#define     APP_CMD_DESC_SIZE_SHIFT                                     16
#define     APP_CMD_DESC_COUNT_MASK                            0xff000000
#define     APP_CMD_DESC_COUNT_SHIFT                                    24

#ifndef __ASSEMBLY__
typedef struct 
{
         HW_DWORD * volatile pWrite;
   const HW_DWORD * volatile pRead;
   const HW_DWORD * volatile pStart;
   const HW_DWORD * volatile pEnd;
} APP_CMD_BUF_DESC;
#endif /* __ASSEMBLY__ */

#define     APP_CMD_CODE_MASK                                  0x000000ff
#define     APP_CMD_CODE_SHIFT                                          0
#define        APP_CMD_CODE_NO_OP                                 (0UL<<0)
#define        APP_CMD_CODE_END_STREAM                            (1UL<<0)
#define        APP_CMD_CODE_ABORT_STREAM                          (2UL<<0)
#define        APP_CMD_CODE_SUSPEND_STREAM                        (3UL<<0)
#define        APP_CMD_CODE_RESUME_STREAM                         (4UL<<0)
#define     APP_CMD_STREAM_INDEX_MASK                          0x0000ff00
#define     APP_CMD_STREAM_INDEX_SHIFT                                  8
#define     APP_CMD_NUM_ADD_CMD_WORDS_MASK                     0x00ff0000
#define     APP_CMD_NUM_ADD_CMD_WORDS_SHIFT                             16

#define  APP_MESSAGE_INTF_DESC_REG                          (APP_RAM + 0x34)
#define     APP_MSG_DESC_OFFSET_MASK                           0x0000ffff
#define     APP_MSG_DESC_OFFSET_SHIFT                                   0
#define     APP_MSG_DESC_SIZE_MASK                             0x00ff0000
#define     APP_MSG_DESC_SIZE_SHIFT                                     16
#define     APP_MSG_DESC_COUNT_MASK                            0xff000000
#define     APP_MSG_DESC_COUNT_SHIFT                                    24

#ifndef __ASSEMBLY__
typedef struct 
{
         HW_DWORD * volatile pWrite;
   const HW_DWORD * volatile pRead;
   const HW_DWORD * volatile pStart;
   const HW_DWORD * volatile pEnd;
} APP_MSG_BUF_DESC;
#endif /* __ASSEMBLY__ */

#define     APP_MSG_CODE_MASK                                  0x000000ff
#define     APP_MSG_CODE_SHIFT                                          0
#define        APP_MSG_CODE_NULL                                  (0UL<<0)
#define        APP_MSG_CODE_DEBUG                                 (1UL<<0)
#define        APP_MSG_CODE_CMD_ACK                               (2UL<<0)
#define        APP_MSG_CODE_STREAM_INIT                           (4UL<<0)
#define        APP_MSG_CODE_STREAM_TERM                           (5UL<<0)
#define        APP_MSG_CODE_DISP_INIT                             (6UL<<0)
#define        APP_MSG_CODE_DISP_TERM                             (7UL<<0)
#define        APP_MSG_CODE_STREAM_BUF_EMPTY                      (8UL<<0)
#define        APP_MSG_CODE_STREAM_BUF_FULL                       (9UL<<0)
#define        APP_MSG_CODE_STREAM_BUF_DATA_STORED                (0xaUL<<0)
#define        APP_MSG_CODE_STREAM_BUF_LWM                        (0xbUL<<0)

#define  APP_PORT_TBL_DESC_REG                              (APP_RAM + 0x38)
#define     APP_PORT_DESC_OFFSET_MASK                          0x0000ffff
#define     APP_PORT_DESC_OFFSET_SHIFT                                  0
#define     APP_PORT_DESC_SIZE_MASK                            0x00ff0000
#define     APP_PORT_DESC_SIZE_SHIFT                                    16
#define     APP_PORT_DESC_COUNT_MASK                           0xff000000
#define     APP_PORT_DESC_COUNT_SHIFT                                   24

#define  APP_STREAM_TBL_DESC_REG                            (APP_RAM + 0x3c)
#define     APP_STR_DESC_OFFSET_MASK                           0x0000ffff
#define     APP_STR_DESC_OFFSET_SHIFT                                   0
#define     APP_STR_DESC_SIZE_MASK                             0x00ff0000
#define     APP_STR_DESC_SIZE_SHIFT                                     16
#define     APP_STR_DESC_COUNT_MASK                            0xff000000
#define     APP_STR_DESC_COUNT_SHIFT                                    24


/* The following definitions allow access to port descriptor "registers". */
#define  APP_PORT_DESC_ADDR (((*(LPREG)APP_PORT_TBL_DESC_REG) & APP_PORT_DESC_OFFSET_MASK) >> APP_PORT_DESC_OFFSET_SHIFT)
#define  APP_PORT_DESC_SIZE (((*(LPREG)APP_PORT_TBL_DESC_REG) & APP_PORT_DESC_SIZE_MASK) >> APP_PORT_DESC_SIZE_SHIFT)
#define  APP_PORT_DESC_COUNT (((*(LPREG)APP_PORT_TBL_DESC_REG) & APP_PORT_DESC_COUNT_MASK) >> APP_PORT_DESC_COUNT_SHIFT)

#ifndef __ASSEMBLY__
typedef struct
{
         HW_DWORD uControl;
         HW_DWORD uChannelStatus;
   const HW_DWORD uSampleRate;
   const HW_WORD  uPortStatus;
   const HW_BYTE  uPortCaps;
         HW_BYTE  uPortWrap;
   const HW_DWORD uPortAttenuation;
} APP_PORT_DESC;
#endif /* __ASSEMBLY__ */

#define  APP_PORT_CTRL_REG(x)                (APP_RAM + APP_PORT_DESC_ADDR + ((x)*APP_PORT_DESC_SIZE) + 0x00)
#define     APP_PORT_CTRL_MASK                                       0x01
#define     APP_PORT_CTRL_SHIFT                                         0
#define        APP_PORT_CTRL_DISABLE                              (0UL<<0)
#define        APP_PORT_CTRL_ENABLE                               (1UL<<0)
#define     APP_PORT_FMT_SER_DATA_FMT_MASK                     0x00000002
#define     APP_PORT_FMT_SER_DATA_FMT_SHIFT                             1
#define        APP_PORT_FMT_LEFT_JUSTIFIED                        (0UL<<1)
#define        APP_PORT_FMT_RIGHT_JUSTIFIED                       (1UL<<1)
#define     APP_PORT_FMT_PAR_DATA_FMT_MASK                     0x00000002
#define     APP_PORT_FMT_PAR_DATA_FMT_SHIFT                             1
#define        APP_PORT_FMT_MONO                                  (0UL<<1)
#define        APP_PORT_FMT_STEREO                                (1UL<<1)
#define     APP_PORT_CTRL_LRCK_POLARITY_MASK                   0x00000004
#define        APP_PORT_CTRL_LRCK_POLARITY_SHIFT                        2
#define        APP_PORT_CTRL_LRCK_LEFT_HIGH                       (0UL<<2)
#define        APP_PORT_CTRL_LRCK_LEFT_LOW                        (1UL<<2)
#define     APP_PORT_FMT_DATA_SIZE_MASK                        0x000000f0
#define     APP_PORT_FMT_DATA_SIZE_SHIFT                                4
#define        APP_PORT_FMT_DATA_SIZE_24_BIT                      (0UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_23_BIT                      (1UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_22_BIT                      (2UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_21_BIT                      (3UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_20_BIT                      (4UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_19_BIT                      (5UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_18_BIT                      (6UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_17_BIT                      (7UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_16_BIT                      (8UL<<4)
#define        APP_PORT_FMT_DATA_SIZE_IEC60986_EVEN_PARITY     (0xcUL<<4)
#define        APP_PORT_FMT_DATA_SIZE_IEC60986_ODD_PARITY      (0xdUL<<4)
#define        APP_PORT_FMT_DATA_SIZE_IEC60986_NO_PARITY       (0xfUL<<4)
#define     APP_PORT_CTRL_OFFSET_MASK                          0x00000300
#define        APP_PORT_CTRL_OFFSET_SHIFT                               8
#define        APP_PORT_CTRL_OFFSET_0_BITS                        (0UL<<8)
#define        APP_PORT_CTRL_OFFSET_1_BITS                        (1UL<<8)
#define        APP_PORT_CTRL_OFFSET_2_BITS                        (2UL<<8)
#define        APP_PORT_CTRL_OFFSET_3_BITS                        (3UL<<8)
#define     APP_PORT_FMT_OSC_SER_PORT_ENABLE_MASK              0x00001000
#define     APP_PORT_FMT_OSC_SER_PORT_ENABLE_SHIFT                     12
#define        APP_PORT_FMT_OSC_SER_PORT_DISABLE                  (0UL<<12)
#define        APP_PORT_FMT_OSC_SER_PORT_ENABLE                   (1UL<<12)
#define     APP_PORT_FMT_OSC_MULT_MASK                          0x0000e000
#define     APP_PORT_FMT_OSC_MULT_SHIFT                                 13
#define        APP_PORT_FMT_OSC_MULT_512                          (0UL<<13)
#define        APP_PORT_FMT_OSC_MULT_384                          (1UL<<13)
#define        APP_PORT_FMT_OSC_MULT_256                          (2UL<<13)
#define        APP_PORT_FMT_OSC_MULT_192                          (3UL<<13)
#define        APP_PORT_FMT_OSC_MULT_128                          (4UL<<13)
#define        APP_PORT_FMT_OSC_MULT_96                           (5UL<<13)
#define        APP_PORT_FMT_OSC_MULT_64                           (6UL<<13)
#define        APP_PORT_FMT_OSC_MULT_32                           (7UL<<13)
#define     APP_PORT_PIO_CTRL_MASK                              0x000f0000
#define     APP_PORT_PIO_CTRL_SHIFT                                     16  
#define     APP_PORT_FMT_CLK_SEL_MASK                           0x00700000
#define     APP_PORT_FMT_CLK_SEL_SHIFT                                  20
#define     APP_PORT_FMT_SER_RX_SLAVE_MASK                      0x00800000
#define     APP_PORT_FMT_SER_RX_SLAVE_SHIFT                             23
#define        APP_PORT_FMT_SER_RX_MASTER                         (0UL<<23)
#define        APP_PORT_FMT_SER_RX_SLAVE                          (1UL<<23)
#define     APP_PORT_CTRL_DOWN_MIX_ENABLE_MASK                  0x01000000
#define     APP_PORT_CTRL_DOWN_MIX_ENABLE_SHIFT                         24
#define        APP_PORT_CTRL_DOWN_MIX_DISABLE                      (0UL<<24)
#define        APP_PORT_CTRL_DOWN_MIX_ENABLE                       (1UL<<24)

#define  APP_PORT_CHAN_STAT_REG(x)           (APP_RAM + APP_PORT_DESC_ADDR + ((x)*APP_PORT_DESC_SIZE) + 0x04)
#define     APP_PORT_CHAN_STAT_PRO_MASK                        0x00000001
#define     APP_PORT_CHAN_STAT_PRO_SHIFT                                0
#define        APP_PORT_CHAN_STAT_CONSUMER                        (0UL<<0)
#define        APP_PORT_CHAN_STAT_PRO                             (1UL<<0)
#define     APP_PORT_CHAN_STAT_NON_AUDIO_MASK                  0x00000002
#define     APP_PORT_CHAN_STAT_NON_AUDIO_SHIFT                          1
#define        APP_PORT_CHAN_STAT_AUDIO                           (0UL<<1)
#define        APP_PORT_CHAN_STAT_NON_AUDIO                       (1UL<<1)
#define     APP_PORT_CHAN_STAT_COPYRIGHT_MASK                  0x00000004
#define     APP_PORT_CHAN_STAT_COPYRIGHT_SHIFT                          2
#define        APP_PORT_CHAN_STAT_COPY                            (0UL<<2)
#define        APP_PORT_CHAN_STAT_COPYRIGHT                       (1UL<<2)
#define     APP_PORT_CHAN_STAT_PREEMPHASIS_MASK                0x00000038
#define     APP_PORT_CHAN_STAT_PREEMPHASIS_SHIFT                        3
#define        APP_PORT_CHAN_STAT_NO_PREEMPHASIS                  (0UL<<3)
#define        APP_PORT_CHAN_STAT_PREEMPHASIS_50_15               (4UL<<3)
#define     APP_PORT_CHAN_STAT_MODE_MASK                       0x000000c0
#define     APP_PORT_CHAN_STAT_MODE_SHIFT                               6
#define        APP_PORT_CHAN_STAT_MODE_0                          (0UL<<6)
#define     APP_PORT_CHAN_STAT_CATEGORY_MASK                   0x00007f00
#define     APP_PORT_CHAN_STAT_CATEGORY_SHIFT                           8
#define        APP_PORT_CHAN_STAT_CAT_GENERAL                     (0UL<<8)
#define        APP_PORT_CHAN_STAT_CAT_BROADCAST                  (14UL<<8)
#define     APP_PORT_CHAN_STAT_GENERATION_MASK                 0x00008000
#define     APP_PORT_CHAN_STAT_GENERATION_SHIFT                         15
#define        APP_PORT_CHAN_STAT_GEN_NO_INDICATION               (0UL<<15)
#define        APP_PORT_CHAN_STAT_GEN_ORIGINAL                    (1UL<<15)
#define     APP_PORT_CHAN_STAT_SOURCE_NUM_MASK                 0x000f0000
#define     APP_PORT_CHAN_STAT_SOURCE_NUM_SHIFT                         16
#define        APP_PORT_CHAN_STAT_SOURCE_IGNORE                   (0UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_1                        (1UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_2                        (2UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_3                        (3UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_4                        (4UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_5                        (5UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_6                        (6UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_7                        (7UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_8                        (8UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_9                        (9UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_10                       (10UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_11                       (11UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_12                       (12UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_13                       (13UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_14                       (14UL<<16)
#define        APP_PORT_CHAN_STAT_SOURCE_15                       (15UL<<16)
#define     APP_PORT_CHAN_STAT_CHAN_NUM_MASK                   0x00f00000
#define     APP_PORT_CHAN_STAT_CHAN_NUM_SHIFT                           20
#define        APP_PORT_CHAN_STAT_CHAN_IGNORE                     (0UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_1                          (1UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_LEFT                       (1UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_2                          (2UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_RIGHT                      (2UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_3                          (3UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_4                          (4UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_5                          (5UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_6                          (6UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_7                          (7UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_8                          (8UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_9                          (9UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_10                         (10UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_11                         (11UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_12                         (12UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_13                         (13UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_14                         (14UL<<20)
#define        APP_PORT_CHAN_STAT_CHAN_15                         (15UL<<20)
#define     APP_PORT_CHAN_STAT_SAMP_FREQ_MASK                  0x0f000000
#define     APP_PORT_CHAN_STAT_SAMP_FREQ_SHIFT                          24
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_22KHZ                 (4UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_44KHZ                 (0UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_88KHZ                 (8UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_176KHZ                (12UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_24KHZ                 (6UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_48KHZ                 (2UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_96KHZ                 (10UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_192KHZ                (14UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_32KHZ                 (3UL<<24)
#define        APP_PORT_CHAN_STAT_SAMP_FREQ_UNKNOWN               (1UL<<24)
#define     APP_PORT_CHAN_STAT_CLK_ACCURACY_MASK               0x30000000
#define     APP_PORT_CHAN_STAT_CLK_ACCURACY_SHIFT                       28
#define        APP_PORT_CHAN_STAT_CLK_ACC_LEVEL_1                 (2UL<<28)
#define        APP_PORT_CHAN_STAT_CLK_ACC_LEVEL_2                 (0UL<<28)
#define        APP_PORT_CHAN_STAT_CLK_ACC_LEVEL_3                 (1UL<<28)
#define        APP_PORT_CHAN_STAT_CLK_ACC_ASYNC                   (3UL<<28)

#define  APP_PORT_SAMPLE_RATE_REG(x)         (APP_RAM + APP_PORT_DESC_ADDR + ((x)*APP_PORT_DESC_SIZE) + 0x08)
#define     APP_PORT_SAMP_RATE_MASK                            0x000fffff
#define     APP_PORT_SAMP_RATE_SHIFT                                    0

#define  APP_PORT_STATUS_CAP_WRAP_REG(x)     (APP_RAM + APP_PORT_DESC_ADDR + ((x)*APP_PORT_DESC_SIZE) + 0x0c)

#define     APP_PORT_TYPE_DIR_MASK                             0x00010000
#define     APP_PORT_TYPE_DIR_SHIFT                                    16
#define        APP_PORT_TYPE_OUTPUT                              (0UL<<16)
#define        APP_PORT_TYPE_INPUT                               (1UL<<16)
#define     APP_PORT_ENCODED_DATA_MASK                         0x00020000
#define     APP_PORT_ENCODED_DATA_SHIFT                                17
#define        APP_PORT_NOT_ENCODED                              (0UL<<17)
#define        APP_PORT_ENCODED                                  (0UL<<17)
#define     APP_PORT_TYPE_PAR_MASK                             0x00040000
#define     APP_PORT_TYPE_PAR_SHIFT                                    18
#define        APP_PORT_TYPE_SERIAL                              (0UL<<18)
#define        APP_PORT_TYPE_PARALLEL                            (1UL<<18)
#define     APP_PORT_CHANNEL_STATUS_MASK                       0x00080000
#define     APP_PORT_CHANNEL_STATUS_SHIFT                              19
#define        APP_PORT_CHANNEL_STATUS_NO                        (0UL<<19)
#define        APP_PORT_CHANNEL_STATUS_YES                       (1UL<<19)
#define     APP_PORT_TYPE_MASK                                 0x00700000
#define     APP_PORT_TYPE_SHIFT                                        20
#define        APP_PORT_TYPE_DAC_ADC                             (0UL<<20)
#define        APP_PORT_TYPE_SPDIF                               (1UL<<20)
#define        APP_PORT_TYPE_RF_MOD                              (2UL<<20)
#define        APP_PORT_TYPE_BTSC_ENCODER                        (3UL<<20)
#define        APP_PORT_TYPE_HDMI                                (4UL<<20)
#define     APP_PORT_WRAP_ENABLE_MASK                          0x01000000
#define     APP_PORT_WRAP_ENABLE_SHIFT                                 24 
#define        APP_PORT_WRAP_STREAM                              (0UL<<24)
#define        APP_PORT_WRAP_PORT                                (1UL<<24)
#define     APP_PORT_WRAP_SOURCE_PORT_MASK                     0xf0000000
#define     APP_PORT_WRAP_SOURCE_PORT_SHIFT                            28

#define  APP_PORT_ATTENUATION_REG(x)     (APP_RAM + APP_PORT_DESC_ADDR + ((x)*APP_PORT_DESC_SIZE) + 0x10)

#define     APP_PORT_ATTENUATION_LEFT_MASK                     0x0000ffff
#define     APP_PORT_ATTENUATION_LEFT_SHIFT                             0
#define     APP_PORT_ATTENUATION_RIGHT_MASK                    0xffff0000
#define     APP_PORT_ATTENUATION_RIGHT_SHIFT                           16

/* The following definitions allow access to stream descriptor "registers". */
#define  APP_STREAM_DESC_ADDR (((*(LPREG)APP_STREAM_TBL_DESC_REG) & APP_STR_DESC_OFFSET_MASK) >> APP_STR_DESC_OFFSET_SHIFT)
#define  APP_STREAM_DESC_SIZE (((*(LPREG)APP_STREAM_TBL_DESC_REG) & APP_STR_DESC_SIZE_MASK) >> APP_STR_DESC_SIZE_SHIFT)
#define  APP_STREAM_DESC_COUNT (((*(LPREG)APP_STREAM_TBL_DESC_REG) & APP_STR_DESC_COUNT_MASK) >> APP_STR_DESC_COUNT_SHIFT)

#ifndef __ASSEMBLY__
typedef struct
{
         HW_DWORD uControl;
         HW_DWORD uFormat;
         HW_WORD  uSampleRate;
         HW_WORD  uConversionRate;
   const HW_WORD  uStatus;
   const HW_WORD  uStreamCaps;
         HW_DWORD * volatile pWrite;
         HW_DWORD * volatile pRead;
         HW_DWORD * volatile pStart;
         HW_DWORD * volatile pEnd;
         HW_DWORD uAttenuation;
         HW_DWORD uChanSize;
         HW_DWORD uLowWatermark;
         HW_DWORD uPatchMap;
} APP_STREAM_DESC;
#endif /* __ASSEMBLY__ */

#define  APP_STREAM_CTRL_REG(x)              (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x00)
#define     APP_STR_CTRL_RUN_MASK                              0x00000001
#define     APP_STR_CTRL_RUN_SHIFT                                      0
#define        APP_STR_CTRL_RUN_DISABLE                           (0UL<<0)
#define        APP_STR_CTRL_RUN_ENABLE                            (1UL<<0)
#define     APP_STR_CTRL_MUTE_MASK                             0x00000002
#define     APP_STR_CTRL_MUTE_SHIFT                                     1
#define        APP_STR_CTRL_UNMUTE                               (0UL<<1)
#define        APP_STR_CTRL_MUTE                                 (1UL<<1)
#define     APP_STR_CTRL_CHAN_MAP_MASK                         0x0000000c
#define     APP_STR_CTRL_CHAN_MAP_SHIFT                                 2
#define        APP_STR_CTRL_CHAN_MAP_LL_RR                        (0UL<<2)
#define        APP_STR_CTRL_CHAN_MAP_LL_LR                        (1UL<<2)
#define        APP_STR_CTRL_CHAN_MAP_RL_RR                        (2UL<<2)
#define        APP_STR_CTRL_CHAN_MAP_RL_LR                        (3UL<<2)
#define     APP_STR_CTRL_STR_SRC_MASK                          0x00000010
#define     APP_STR_CTRL_STR_SRC_SHIFT                                  4
#define        APP_STR_CTRL_STR_SRC_DSP                           (0UL<<4)
#define        APP_STR_CTRL_STR_SRC_HOST                          (1UL<<4)
#define     APP_STR_CTRL_MODE_MASK                             0x00000020
#define     APP_STR_CTRL_MODE_SHIFT                                     5
#define        APP_STR_CTRL_MODE_CONTINUOUS                       (1UL<<5)
#define        APP_STR_CTRL_MODE_FRAME                            (0UL<<5)
#define     APP_STR_CTRL_REPEAT_MASK                           0x00000040
#define     APP_STR_CTRL_REPEAT_SHIFT                                   6
#define        APP_STR_CTRL_REPEAT_MUTE                           (0UL<<6)
#define        APP_STR_CTRL_REPEAT_AUDIBLE                        (1UL<<6)
#define        APP_STR_CTRL_REPEAT_ONESHOT                        (0UL<<6)
#define        APP_STR_CTRL_REPEAT_LOOP                           (1UL<<6)
#define     APP_STR_CTRL_SPDIF_STAT_CTRL_MASK                  0x00000080
#define     APP_STR_CTRL_SPDIF_STAT_CTRL_SHIFT                          7
#define        APP_STR_SPDIF_STAT_CTRL_BITSTREAM                  (0UL<<7)
#define        APP_STR_SPDIF_STAT_CTRL_HOST                       (1UL<<7)
#define     APP_STR_CTRL_NUM_FRAMES_MASK                       0x00000f00
#define     APP_STR_CTRL_NUM_FRAMES_SHIFT                               8
#define     APP_STR_CTRL_NUM_CHAN_MASK                         0x000f0000
#define     APP_STR_CTRL_NUM_CHAN_SHIFT                                16
#define     APP_STR_CTRL_LEFT_CHAN_NUM_MASK                    0x07000000
#define     APP_STR_CTRL_LEFT_CHAN_NUM_SHIFT                           24
#define     APP_STR_CTRL_RIGHT_CHAN_NUM_MASK                   0x38000000
#define     APP_STR_CTRL_RIGHT_CHAN_NUM_SHIFT                          27
#define     APP_STR_CTRL_DEEMPHASIS_ENABLE_MASK                0x40000000
#define     APP_STR_CTRL_DEEMPHASIS_ENABLE_SHIFT                       30

#define  APP_STREAM_FORMAT_REG(x)            (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x04)
#define     APP_STR_FMT_REC_MASK                               0x00000001
#define     APP_STR_FMT_REC_SHIFT                                       0
#define        APP_STR_FMT_PLAY                                   (0UL<<0)
#define        APP_STR_FMT_REC                                    (1UL<<0)
#define     APP_STR_FMT_DUAL_MONO_MASK                         0x00000002
#define     APP_STR_FMT_DUAL_MONO_SHIFT                                 1
#define        APP_STR_FMT_NOT_DUAL_MONO                          (0UL<<1)
#define        APP_STR_FMT_DUAL_MONO                              (1UL<<1)
#define     APP_STR_FMT_SAMPLE_SIZE_MASK                       0x0000007c
#define     APP_STR_FMT_SAMPLE_SIZE_SHIFT                               2
#define        APP_STR_FMT_SAMPLE_SIZE(x) ((((unsigned long)(x)-1)<<APP_STR_FMT_SAMPLE_SIZE_SHIFT) & APP_STR_FMT_SAMPLE_SIZE_MASK)
#define     APP_STR_FMT_NUM_CHAN_MASK                          0x00000380
#define     APP_STR_FMT_NUM_CHAN_SHIFT                                  7
#define        APP_STR_FMT_NUM_CHAN(x) ((((unsigned long)(x)-1)<<APP_STR_FMT_NUM_CHAN_SHIFT) & APP_STR_FMT_NUM_CHAN_MASK)
#define     APP_STR_FMT_DATA_FMT_MASK                          0x00003c00
#define     APP_STR_FMT_DATA_FMT_SHIFT                                 10
#define        APP_STR_FMT_LPCM                                   (0UL<<10)
#define     APP_STR_FMT_ENDIAN_MASK                            0x00004000        
#define     APP_STR_FMT_ENDIAN_SHIFT                                    14
#define        APP_STR_FMT_LITTLE_ENDIAN                          (0UL<<14)
#define        APP_STR_FMT_BIG_ENDIAN                             (1UL<<14)

#define  APP_STREAM_SAMPLE_CONVERSION_RATE_REG(x)    (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x08)
#define     APP_STR_SAMP_RATE_MASK                             0x0000ffff
#define     APP_STR_SAMP_RATE_SHIFT                                     0
#define     APP_STR_CONVERSION_SAMP_RATE_MASK                  0xffff0000
#define     APP_STR_CONVERSION_SAMP_RATE_SHIFT                         16

#define  APP_STREAM_STATUS_CAP_REG(x)        (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x0c)
#define     APP_STR_STAT_BUF_OVR_UNDR_MASK                     0x00000001
#define     APP_STR_STAT_BUF_OVR_UNDR_SHIFT                             0
#define        APP_STR_STAT_BUF_OVERRUN                           (0UL<<0)
#define        APP_STR_STAT_BUF_UNDERRUN                          (1UL<<0)
#define     APP_STR_STAT_FMT_ERR_MASK                          0x00000002
#define     APP_STR_STAT_FMT_ERR_SHIFT                                  1
#define     APP_STR_STAT_FRAME_ERR_MASK                        0x00000004
#define     APP_STR_STAT_FRAME_ERR_SHIFT                                2
#define     APP_STR_STAT_STREAM_PRESENT                        0x00000008
#define     APP_STR_STAT_STREAM_PRESENT_SHIFT                           3
#define     APP_STR_CAP_TYPE_MASK                              0x000f0000
#define     APP_STR_CAP_TYPE_SHIFT                                     16
#define         APP_STR_CAP_TYPE0                                (0UL<<16)
#define         APP_STR_CAP_TYPE1                                (1UL<<16)
#define         APP_STR_CAP_TYPE2                                (2UL<<16)
#define         APP_STR_CAP_TYPE3                                (3UL<<16)
#define     APP_STR_CAP_FRAME_MODE_MASK                         0x00100000
#define     APP_STR_CAP_FRAME_MODE_SHIFT                                20
#define     APP_STR_CAP_CONT_MODE_MASK                          0x00200000
#define     APP_STR_CAP_CONT_MODE_SHIFT                                 21
#define     APP_STR_CAP_ATTENUATION_MASK                        0x00400000
#define     APP_STR_CAP_ATTENUATION_SHIFT                               22

#define  APP_STREAM_WRITE_PTR_REG(x)         (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x10)

#define  APP_STREAM_READ_PTR_REG(x)          (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x14)

#define  APP_STREAM_START_PTR_REG(x)         (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x18)

#define  APP_STREAM_END_PTR_REG(x)           (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x1c)

#define  APP_STREAM_ATTENUATION_REG(x)       (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x20)
#define     APP_STR_LEFT_ATTEN_MASK                            0x0000ffff
#define     APP_STR_LEFT_ATTEN_SHIFT                                    0
#define     APP_STR_RIGHT_ATTEN_MASK                           0xffff0000
#define     APP_STR_RIGHT_ATTEN_SHIFT                                   16
#define        APP_STR_ATTEN_MILLI_DB(x)                       ((x)*4/3000)

#define  APP_STREAM_CHAN_SIZE_REG(x)         (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x24)
#define     APP_STR_CHAN_SIZE_MASK                             0x0000ffff
#define     APP_STR_CHAN_SIZE_SHIFT                                     0

#define  APP_STREAM_LOW_WATERMARK_REG(x)     (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x28)

#define  APP_STREAM_PATCH_MAP_REG(x)         (APP_RAM + APP_STREAM_DESC_ADDR + ((x)*APP_STREAM_DESC_SIZE) + 0x2c)
#define     APP_STR_PATCH_MAP_UNATTEN_MASK                     0x0000ffff
#define     APP_STR_PATCH_MAP_UNATTEN_SHIFT                             0
#define     APP_STR_PATCH_MAP_ATTEN_MASK                       0xffff0000
#define     APP_STR_PATCH_MAP_ATTEN_SHIFT                               16


/* APP Host/Audio Interface Register definitions */
#define  APP_HIF_CTRL_REG                                   (APP_BASE+0x00)
#define     APP_HIF_CTRL_ENABLE_MASK                           0x00000001
#define     APP_HIF_CTRL_ENABLE_SHIFT                                   0
#define        APP_HIF_CTRL_DISABLE                               (0UL<<0)
#define        APP_HIF_CTRL_ENABLE                                (1UL<<0)
#define     APP_HIF_CTRL_RUN_MASK                              0x00000002
#define     APP_HIF_CTRL_RUN_SHIFT                                      1
#define        APP_HIF_CTRL_RESET                                 (0UL<<1)
#define        APP_HIF_CTRL_RUN                                   (1UL<<1)
#define     APP_HIF_CTRL_BREAK_MASK                            0x00000008
#define     APP_HIF_CTRL_BREAK_SHIFT                                    3
#define        APP_HIF_CTRL_NO_BREAK                              (0UL<<3)
#define        APP_HIF_CTRL_BREAK                                 (1UL<<3)
#define     APP_HIF_CTRL_LOWPOW_CLK_DIV_MASK                   0x000000F0
#define     APP_HIF_CTRL_LOWPOW_CLK_DIV_SHIFT                           4

#define  APP_HIF_STATUS_REG                                 (APP_BASE+0x04)
#define     APP_HIF_STATUS_MASK                                0x00000001
#define     APP_HIF_STATUS_SHIFT                                        0
#define        APP_HIF_STATUS_RESET                               (0UL<<0)
#define        APP_HIF_STATUS_READY                               (1UL<<0)

#define  APP_HIF_MC_INTF_CTL_REG                            (APP_BASE+0x08)

#define  APP_HIF_HOST_INTR_ENABLE_REG                       (APP_BASE+0x10)
#define  APP_HIF_HOST_INTR_STATUS_REG                       (APP_BASE+0x14)
#define     APP_HIF_PROC_EXCEPT_MASK                           0x00000001
#define     APP_HIF_PROC_EXCEPT_SHIFT                                   0
#define     APP_HIF_ACP_BUS_ERR_MASK                           0x00000004
#define     APP_HIF_ACP_BUS_ERR_SHIFT                                   2
#define     APP_HIF_APP_BUS_ERR_MASK                           0x00000008
#define     APP_HIF_APP_BUS_ERR_SHIFT                                   3
#define     APP_HIF_UCODE_INT_MASK                             0x00000080
#define     APP_HIF_UCODE_INT_SHIFT                                     7

#define  APP_HIF_UCODE_INTR_ENABLE_REG                      (APP_BASE+0x20)
#define  APP_HIF_UCODE_INTR_RESET_STATUS_REG                (APP_BASE+0x24)
#define  APP_HIF_UCODE_INTR_SET_STATUS_REG                  (APP_BASE+0x28)
#define     APP_HIF_APP_RDY_MASK                               0x00000001
#define     APP_HIF_APP_RDY_SHIFT                                       0
#define     APP_HIF_APP_BRK_MASK                               0x00000002
#define     APP_HIF_APP_BRK_SHIFT                                       1
#define     APP_HIF_APP_INT_ERR_MASK                           0x00000004
#define     APP_HIF_APP_INT_ERR_SHIFT                                   2
#define     APP_HIF_CMD_ACCEPTED_MASK                          0x00000010
#define     APP_HIF_CMD_ACCEPTED_SHIFT                                  4
#define     APP_HIF_CMD_BUF_EMPTY_MASK                         0x00000020
#define     APP_HIF_CMD_BUF_EMPTY_SHIFT                                 5
#define     APP_HIF_MSG_RDY_MASK                               0x00000040
#define     APP_HIF_MSG_RDY_SHIFT                                       6
#define     APP_HIF_MSG_BUF_OVR_MASK                           0x00000080
#define     APP_HIF_MSG_BUF_OVR_SHIFT                                   7

#define  APP_HIF_CMD_PREEMPT_ENABLE_REG                     (APP_BASE+0x30)
#define  APP_HIF_CMD_SET_STATUS_REG                         (APP_BASE+0x34)
#define  APP_HIF_CMD_RESET_STATUS_REG                       (APP_BASE+0x38)
#define     APP_HIF_CMD_ABORT_MASK                             0x00000001
#define     APP_HIF_CMD_ABORT_SHIFT                                     0
#define     APP_HIF_CMD_UCODE_CMD_RDY_MASK                     0x00000002
#define     APP_HIF_CMD_UCODE_CMD_RDY_SHIFT                             1
#define  APP_HIF_IPC_EVENT_ENABLE_REG                       (APP_BASE+0x40)
#define  APP_HIF_IPC_EVENT_SET_STATUS_REG                   (APP_BASE+0x44)
#define  APP_HIF_IPC_EVENT_R_STATUS_REG                 (APP_BASE+0x48)


/*********************/
/* TSP definitions   */
/*********************/
#define TSP_SIZE               (0x10000)
#define TEMPEST_TSP_MAP(x)     (TEMPEST_BASE + 0x080000 + ((x) * TSP_SIZE))
#define    TSP_RAM(x)             (TEMPEST_TSP_MAP(x) + 0x0000)
#define    TSP_LOCAL_IO(x)        (TEMPEST_TSP_MAP(x) + 0x5000)
#define    TSP_FILTER_RAM(x)      (TEMPEST_TSP_MAP(x) + 0x6000)
#define    TSP_KEY_RAM(x)         (TEMPEST_TSP_MAP(x) + 0x7000)
#define    TSP_BASE(x)            (TEMPEST_TSP_MAP(x) + 0x8000)

#define TEMPEST_TSP_DMA_IN(x)  (TEMPEST_BASE + 0x100000 + ((x)*0x20000))
#define TEMPEST_TSP_DMA_OUT(x) (TEMPEST_BASE + 0x110000 + ((x)*0x20000))

#define TSP_PSI_BUFFER_TABLE_DESCRIPTOR_REG(unit)       (TSP_RAM(unit) + 0x0044)
#define TSP_XPRT_BUFFER_TABLE_DESCRIPTOR_REG(unit)      (TSP_RAM(unit) + 0x0048)
#define TSP_EVENT_LOG_BUFFER_TABLE_DESCRIPTOR_REG(unit) (TSP_RAM(unit) + 0x004C)
#define    TSP_TBL_OFFSET_MASK                                      (0x0000FFFF)
#define    TSP_TBL_OFFSET_SHIFT                                           (0)
#define    TSP_TBL_DESC_SIZE_MASK                                   (0x00FF0000)
#define    TSP_TBL_DESC_SIZE_SHIFT                                        (16)
#define    TSP_TBL_NO_DESCRIPTORS_MASK                              (0xFF000000)
#define    TSP_TBL_NO_DESCRIPTORS_SHIFT                                   (24)

#define    TSP_KEY_ADDR_LOW_EVEN(dmx,index) (TEMPEST_TSP_MAP(dmx) + 0x7800 + (index*16))
#define    TSP_KEY_ADDR_HIGH_EVEN(dmx,index) (TEMPEST_TSP_MAP(dmx) + 0x7804 + (index*16))
#define    TSP_KEY_ADDR_LOW_ODD(dmx,index) (TEMPEST_TSP_MAP(dmx) + 0x7808 + (index*16))
#define    TSP_KEY_ADDR_HIGH_ODD(dmx,index) (TEMPEST_TSP_MAP(dmx) + 0x780C + (index*16))

/************************************************
 * TSP Buffer Descriptor Definitions and Macros *
 ************************************************/

#define TSP_BUFF_DESC_WRITE_OFFSET          (0)          /* The number of words offset this address is from the base of the buffer descriptor */
#define TSP_BUFF_DESC_WRITE_MASK            (0xFFFFFFFF) /* Mask for the valid data */
#define TSP_BUFF_DESC_READ_OFFSET           (1)          /* The number of words offset this address is from the base of the buffer descriptor */
#define TSP_BUFF_DESC_READ_MASK             (0xFFFFFFFF) /* Mask for the valid data */
#define TSP_BUFF_DESC_START_OFFSET          (2)          /* The number of words offset this address is from the base of the buffer descriptor */
#define TSP_BUFF_DESC_START_MASK            (0xFFFFFFFF) /* Mask for the valid data */
#define TSP_BUFF_DESC_END_OFFSET            (3)          /* The number of words offset this address is from the base of the buffer descriptor */
#define TSP_BUFF_DESC_END_MASK              (0xFFFFFFFF) /* Mask for the valid data */
#define TSP_BUFF_DESC_INT_INTERVAL_OFFSET   (4)          /* The number of words offset this address is from the base of the buffer descriptor */
#define TSP_BUFF_DESC_INT_INTERVAL_MASK     (0xFFFFFFFF) /* Mask for the valid data */
#define TSP_BUFF_DESC_COUNT_OFFSET          (5)          /* The number of words offset this address is from the base of the buffer descriptor */
#define TSP_BUFF_DESC_COUNT_MASK            (0xFFFFFFFF) /* Mask for the valid data */

/* Macro:      CNXT_TSP_BUFF_GET_WRITE_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The write address of the buffer.                                         */
#define CNXT_TSP_BUFF_GET_WRITE_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+TSP_BUFF_DESC_WRITE_OFFSET,TSP_BUFF_DESC_WRITE_MASK))

/* Macro:      CNXT_TSP_BUFF_SET_WRITE_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the write address of this buffer.     */
/* Returns:    Nothing.                                                                 */
#define CNXT_TSP_BUFF_SET_WRITE_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+TSP_BUFF_DESC_WRITE_OFFSET,TSP_BUFF_DESC_WRITE_MASK,(value)))

/* Macro:      CNXT_TSP_BUFF_GET_READ_ADDRESS                                           */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The read address of the buffer.                                          */
#define CNXT_TSP_BUFF_GET_READ_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+TSP_BUFF_DESC_READ_OFFSET,TSP_BUFF_DESC_START_MASK))

/* Macro:      CNXT_TSP_BUFF_SET_READ_ADDRESS                                           */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the read address of this buffer.      */
/* Returns:    Nothing.                                                                 */
#define CNXT_TSP_BUFF_SET_READ_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+TSP_BUFF_DESC_READ_OFFSET,TSP_BUFF_DESC_READ_MASK,(value)))

/* Macro:      CNXT_TSP_BUFF_GET_START_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The start address of the buffer.                                         */
#define CNXT_TSP_BUFF_GET_START_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+TSP_BUFF_DESC_START_OFFSET,TSP_BUFF_DESC_START_MASK))

/* Macro:      CNXT_TSP_BUFF_SET_START_ADDRESS                                          */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the start address of this buffer.     */
/* Returns:    Nothing.                                                                 */
#define CNXT_TSP_BUFF_SET_START_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+TSP_BUFF_DESC_START_OFFSET,TSP_BUFF_DESC_START_MASK,(value)))

/* Macro:      CNXT_TSP_BUFF_GET_END_ADDRESS                                            */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    The end address of the buffer.                                           */
#define CNXT_TSP_BUFF_GET_END_ADDRESS(buff_desc_addr) \
         (CNXT_GET_VAL((buff_desc_addr)+TSP_BUFF_DESC_END_OFFSET,TSP_BUFF_DESC_END_MASK))

/* Macro:      CNXT_TSP_BUFF_SET_END_ADDRESS                                            */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the end address of this buffer.       */
/* Returns:    Nothing.                                                                 */
#define CNXT_TSP_BUFF_SET_END_ADDRESS(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+TSP_BUFF_DESC_END_OFFSET,TSP_BUFF_DESC_END_MASK,(value)))

/* Macro:      CNXT_TSP_BUFF_SET_INTERRUPT_INTERVAL                                     */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/*                      value - the new value for the interrupt interval of this buffer.*/
/* Returns:    Nothing.                                                                 */
#define CNXT_TSP_BUFF_SET_INTERRUPT_INTERVAL(buff_desc_addr,value) \
         (CNXT_SET_VAL((buff_desc_addr)+TSP_BUFF_DESC_INT_INTERVAL_OFFSET,TSP_BUFF_DESC_INT_INTERVAL_MASK,(value)))

/* Macro:      CNXT_TSP_BUFF_RESET_COUNT                                                */
/* Parameters: buff_desc_addr - this is a pointer to the base of the buffer descriptor. */
/* Returns:    Nothing.                                                                 */
#define CNXT_TSP_BUFF_RESET_COUNT(buff_desc_addr) \
         (CNXT_SET_VAL((buff_desc_addr)+TSP_BUFF_DESC_COUNT_OFFSET,TSP_BUFF_DESC_COUNT_MASK,0))

/* TSP Host/Transport interface Register definitions */
#define TSP_NUM_DEMUXES       (3)

#define ITC_PAR1            (ITC_TSP1)
#define ITC_PAR1_POS        (ITC_TSP1_POS)
#define ITC_PAR1_PIC        (PIC_1)

#define ITC_PAR2            (ITC_TSP2)
#define ITC_PAR2_POS        (ITC_TSP2_POS)
#define ITC_PAR2_PIC        (PIC_1)

                                                              
/* TSP Control Register */
#define TSP_HOST_CTL_REG(unit)      ((volatile HW_DWORD *)(TSP_BASE(unit)+0x00))
#define TSP_ENABLE               (1UL<<0)  /* 0=Disable 1=Enable */
#define TSP_RUN                  (1UL<<1)  /* 0=Reset TSP 1=Run TSP */
#define TSP_BREAK                (1UL<<3)  /* 0=Run 1=TSP Break */
#define TSP_LOW_POW_CLK_DIV_SHIFT   (4)        /* Low power clock divide ratio */
   #define TSP_LOW_POW_CLK_DIV_MASK (0x000000F0)
#define TSP_DMA_TSIN_ENDIAN      (1UL<<8)  /* 0=little endian 1=big endian */    
#define TSP_DMA_TSOUT_ENDIAN     (1UL<<9)  /* 0=little endian 1=big endian */
#define TSP_TSIN_ENABLE          (1UL<<10) /* 0=disable 1=enable */
#define TSP_TSOUT_ENABLE         (1UL<<11) /* 0=disable 1=enable */
#define TSP_TSIN_SOURCE          (1UL<<12) /* 0=NIM 1=DMA */
#define TSP_TSOUT_SOURCE         (1UL<<13) /* 0=NIM 1=DMA */
#define TSP_TSIN_DMA_REQ_ENABLE  (1UL<<14) /* 0=disable 1=enable */
#define TSP_TSOUT_DMA_REQ_ENABLE (1UL<<15) /* 0=disable 1=enable */
#define TSP_TSIN_DMA_THRES       (16)    /* ts_in DMA threshold 00=16, 01=32, 10=48, 11=64  */
   #define TSP_TSIN_DMA_THRES_MASK     (0x00030000)
#define TSP_TSOUT_DMA_THRES      (18)    /* ts_out DMA threshold 00=16, 01=32, 10=48, 11=64  */
   #define TSP_TSOUT_DMA_THRES_MASK    (0x000C0000)
#define TSP_TSOUT_PACE_ENABLE    (1UL<<20) /* 0=Free run 1=Wait on tso_out FIFO full */
#define TSP_TSOUT_WAIT_ENABLE    (1UL<<21) /* 0=Free run 1=Wait on ready from TSS */

/* TSP status register */
#define TSP_STATUS_REG(unit)     ((volatile HW_DWORD *)(TSP_BASE(unit)+0x04))
#define TSP_STATUS_READY         (1UL<<0) /* 1 = TSP ready for operation, 0 = TSP in reset ot coming out of reset. */

/* TSP HOST interupt Enable Register (Enables H/W interrupts to the HOST) */ 
#define TSP_HOST_INT_ENABLE_REG(unit)   ((volatile HW_DWORD *)(TSP_BASE(unit)+0x10))
   #define TSP_HOST_INT_ENABLE_MASK       (0x000001FD)
/* Notes : TSP_HOST_INT_ENABLE_REG
 * bits
 * 31:9 Reserved 
 * 8:0 0=Disable interrupt 1=Enable interrupt
 *     Enables hardware sourced interrupts to the host.
 * 
 * See status register for bit definitions (below).
 */

/* TSP HOST interupt Status Register */
#define TSP_HOST_INT_STATUS_REG(unit)        ((volatile HW_DWORD *)(TSP_BASE(unit)+0x14))
#define TSP_EXCEPTION         (1UL<<0)
#define TSP_ECP_ERR           (1UL<<2)
#define TSP_HSX_ERR           (1UL<<3)
#define TSP_TSI_FIFO_OVRFLW   (1UL<<4)
#define TSP_TSO_FIFO_OVRFLW   (1UL<<5)
#define TSP_DMA_FIFO_OVRFLW   (1UL<<6)
#define TSP_UCODE_INT         (1UL<<7)
#define TSP_CAM_ECM_INT       (1UL<<8)
/* Notes : TSP_HOST_INT_STATUS_REG
 * bits
 * 0 TSP Processor Exception
 * 1 reserved 
 * 2 ECP HSX Bus Error (ECP FIFO Access) 
 * 3 TSP HSX Bus Error (SCP System Bus Access) 
 * 4 TSI FIFO Overflow
 * 5 TSO FIFO Overflow 
 * 6 DMA FIFO Overflow 
 * 7 Microcode Interrupt 
 * 8 CAM ECM Interrupt 
 * 31:9 Reserved 
 *
 * If a bit is 1 the interrupt is asserted. Writing a 1 clears the interrupt for bits 6:0 !!GRB_TODO correction of tempest spec!!, 
 * the other bits are cleared automatically when the appropriate status register is cleared.
 * If any bit is set in both the status and enable registers the interrupt line to the host 
 * CPU (ARM) will be asserted.
 */

/* TSP Microcode Interrupt Enable Register */
#define TSP_UCODE_INT_ENABLE_REG(unit)       ((volatile HW_DWORD *)(TSP_BASE(unit)+0x20))
   #define TSP_UCODE_INT_ENABLE_REG_MASK     (0xFFFFFFFF)
/* Notes : TSP_UCODE_INT_ENABLE_REG
 *   The use of these bits is microcode defined.
 */
 
/* TSP Microcode Interrupt Reset Status Register */  
#define TSP_UCODE_INT_RESET_STATUS_REG(unit) ((volatile HW_DWORD *)(TSP_BASE(unit)+0x24))
/* Notes : TSP_UCODE_INT_RESET_STATUS_REG
 * Microcode interrupts are interrupts to the host issued by the microcode. The use of these bits 
 * is microcode defined. This register is intended to be written by the HOST.
 */

/* TSP Microcode Interrupt Set Status Register */ 
#define TSP_UCODE_INT_SET_STATUS_REG(unit)   ((volatile HW_DWORD *)(TSP_BASE(unit)+0x28))
/* Notes : TSP_UCODE_INT_SET_STATUS_REG
 * These are the bit definitions for the microcode interrupt enable and status
 * registers in the host/transport interface. The TSP_UCODE_INT_SET_STATUS_REG
 * is intended to be written via the UCODE. 
 */
#define TSP_UCODE_INT_TSP_READY        (1UL<<0)  /* TSP Ready (reset or abort complete) */
#define TSP_UCODE_INT_TSP_BRK_PT       (1UL<<1)  /* TSP Breakpoint */
#define TSP_UCODE_INT_TSP_INT_ERR      (1UL<<2)  /* TSP Internal Error */
#define TSP_UCODE_INT_TSP_RESV         (1UL<<3)  /* TSP Reserved (for unit test complete) */
#define TSP_UCODE_INT_TSP_GRP_MASK          (TSP_UCODE_INT_TSP_READY | TSP_UCODE_INT_TSP_BRK_PT | TSP_UCODE_INT_TSP_INT_ERR | TSP_UCODE_INT_TSP_RESV)
#define TSP_UCODE_INT_TS_ACQ           (1UL<<4)  /* Transport Stream Acquired (data now present on input) */
#define TSP_UCODE_INT_TS_LOST          (1UL<<5)  /* Transport Stream Lost (data no longer present on input)  */
#define TSP_UCODE_INT_TS_SYNC_ACQ      (1UL<<6)  /* Sync Acquired (regained sync with transport stream input) */
#define TSP_UCODE_INT_TS_SYNC_LOST     (1UL<<7)  /* Sync Lost (lost sync with transport stream input) */
#define TSP_UCODE_INT_NIM_ERR          (1UL<<8)  /* NIM Error (NIM reports network error) */
#define TSP_UCODE_INT_TPH_ERR          (1UL<<9)  /* TPH Error (Error reported in transport packet header) */
#define TSP_UCODE_INT_STREAM_GRP_MASK     (TSP_UCODE_INT_TS_ACQ|TSP_UCODE_INT_TS_LOST|TSP_UCODE_INT_TS_SYNC_ACQ|TSP_UCODE_INT_TS_SYNC_LOST| \
                                           TSP_UCODE_INT_NIM_ERR|TSP_UCODE_INT_TPH_ERR)
#define TSP_UCODE_INT_CMD_ACCEPT       (1UL<<10) /* Command Accepted */
#define TSP_UCODE_INT_CMD_BUF_EMPTY    (1UL<<11) /* Command Buffer Empty */
#define TSP_UCODE_INT_CMD_GRP_MASK        (TSP_UCODE_INT_CMD_ACCEPT|TSP_UCODE_INT_CMD_BUF_EMPTY)
#define TSP_UCODE_INT_MSG_RDY          (1UL<<12) /* Message Ready */
#define TSP_UCODE_INT_MSG_BUF_OVRFLW   (1UL<<13) /* Message Buffer Overflow */
#define TSP_UCODE_INT_MSG_GRP_MASK        (TSP_UCODE_INT_MSG_RDY|TSP_UCODE_INT_MSG_BUF_OVRFLW)
#define TSP_UCODE_INT_REC_EVT_RDY      (1UL<<14) /* Record Event Ready */
#define TSP_UCODE_INT_REC_EVT_BUF_FULL (1UL<<15) /* Record Event Buffer Full */
#define TSP_UCODE_INT_REC_GRP_MASK        (TSP_UCODE_INT_REC_EVT_RDY|TSP_UCODE_INT_REC_EVT_BUF_FULL)
#define TSP_UCODE_INT_CAM_EMM_RDY      (1UL<<16) /* CAM EMM Ready */
#define TSP_UCODE_INT_CAM_EMM_FULL     (1UL<<17) /* CAM EMM Full */
#define TSP_UCODE_INT_CAM_EMM_OVRFLW   (1UL<<18) /* CAM EMM Overflow */
#define TSP_UCODE_INT_CAM_EMM_GRP_MASK    (TSP_UCODE_INT_CAM_EMM_RDY|TSP_UCODE_INT_CAM_EMM_FULL|TSP_UCODE_INT_CAM_EMM_OVRFLW)
#define TSP_UCODE_INT_RESERVED         (1UL<<19) /* Reserved */
#define TSP_UCODE_INT_DMA_TS_ACQ       (1UL<<20) /* DMA Stream Acquired (data now present on DMA input) */
#define TSP_UCODE_INT_DMA_TS_LOST      (1UL<<21) /* DMA Stream Lost (data no longer present on DMA input) */
#define TSP_UCODE_INT_DMA_SYNC_ACQ     (1UL<<22) /* DMA Sync Acquired (regained sync with DMA input) */
#define TSP_UCODE_INT_DMA_SYNC_LOST    (1UL<<23) /* DMA Sync Lost (lost sync with DMA input) */
#define TSP_UCODE_INT_DMA_GRP_MASK        (TSP_UCODE_INT_DMA_TS_ACQ|TSP_UCODE_INT_DMA_TS_LOST|TSP_UCODE_INT_DMA_SYNC_ACQ|TSP_UCODE_INT_DMA_SYNC_LOST)
#define TSP_UCODE_INT_PLY_EVT_RDY      (1UL<<24) /* Play Event Ready */
#define TSP_UCODE_INT_PLY_EVT_BUF_FULL (1UL<<25) /* Play Event Buffer Full */
#define TSP_UCODE_INT_PLY_GRP_MASK        (TSP_UCODE_INT_PLY_EVT_RDY|TSP_UCODE_INT_PLY_EVT_BUF_FULL)
 
/* TSP Command Preempt Enable Register */ 
#define TSP_CMD_PREEMPT_ENABLE_REG(unit)     ((volatile HW_DWORD *)(TSP_BASE(unit)+0x30))
/* TSP Command Set Status Register */
#define TSP_CMD_SET_STATUS_REG(unit)         ((volatile HW_DWORD *)(TSP_BASE(unit)+0x34))
/* Notes : 
 * Commands are interrupts to the microcode from the host. 
 * The use of these bits is microcode defined. 
 * This register is intended to be written by the host.
 */
/* Interupts to Ucode from the Host, Used by the Host */       
#define TSP_CMD_TSP_ABORT              (1UL<<0)  /* 1=TSP Abort, Abort means return to reset state in cleanest possible manner by microcode means.   */
#define TSP_CMD_TSP_PKT_CMD_RDY        (1UL<<1)  /* 1=TSP Packet Command Word Ready,
                                                 * Packet command word ready means a command word has been placed in the 
                                                 * RAM-based command buffer by the host.
                                                 * The command will be executed at the end of the current packet. It is 
                                                 * intended that the associated bit in the command preempt enable register
                                                 * is not set for this bit.
                                                 */
/* TSP Command Reset Status Register */
#define TSP_CMD_RESET_STATUS_REG(unit)       ((volatile HW_DWORD *)(TSP_BASE(unit)+0x38))
/* Notes : This register is used by the Parser
 * bit
 *  3:0  write 0 = no affect
 *             1 = resets the status bit.
 *       read  0 = status bit is clear.
 *             1 = status bit is set.    
 *  31:4 reserved
 */

/* Inter processor Communication Registers : Not used by Host */
#define TSP_IPC_EVENT_ENABLE_REG(unit)       ((volatile HW_DWORD *)(TSP_BASE(unit)+0x40))
#define TSP_IPC_EVENT_SET_STATUS_REG(unit)   ((volatile HW_DWORD *)(TSP_BASE(unit)+0x44))
#define TSP_IPC_EVENT_RESET_STATUS_REG(unit) ((volatile HW_DWORD *)(TSP_BASE(unit)+0x48))

#define TSP_CAM_ECM_INT_ENABLE_REG(unit)     ((volatile HW_DWORD *)(TSP_BASE(unit)+0x50))
/* Notes : TSP_CAM_ECM_INT_ENABLE_REG
 * bit 
 * 31:8 reserved 
 * 7:0 0=disbled interrupt 1=enable interrupt 
 * The use of these bits is microcode defined, but is intended for NDS ICAM ECM interrupts.
 */
#define TSP_CAM_ECM_RESET_STATUS_REG(unit)      ((volatile HW_DWORD *)(TSP_BASE(unit)+0x54))
/* Notes : TSP_CAM_ECM_RESET_STATUS_REG
 * bit 
 * 31:8 reserved 
 * 7:0 write 0 = no effect 
 *           1 = resets the status bit 
 *     read  0 = status bit is clear 
 *           1 = status bit is set 
 *
 * The use of these bits is microcode defined. This register is intended to be written by the host.
 */
#define TSP_CAM_ECM_SET_STATUS_REG(unit)     ((volatile HW_DWORD *)(TSP_BASE(unit)+0x58))
/* Notes : TSP_CAM_ECM_SET_STATUS_REG
 * bit 
 * 31:4 reserved 
 * 3:0 write 0 = no effect 
 *           1 = sets the status bit 
 *     read  0 = status bit is clear 
 *           1 = status bit is set
 *  The use of these bits is microcode defined. This register is intended to be written by the parser.
 */
#define  TSP_CAM_ECM_REG_MASK                   (0x000000FF)

/* FIFO registers */
#define TSP_TSI_FIFO_FREE_REG(unit)          ((volatile HW_DWORD *)(TSP_BASE(unit)+0x60))
#define TSP_TSO_FIFO_FREE_REG(unit)          ((volatile HW_DWORD *)(TSP_BASE(unit)+0x64))
#define TSP_DMA_FIFO_FREE_REG(unit)          ((volatile HW_DWORD *)(TSP_BASE(unit)+0x68))
   #define FIFO_FREE_REG_MASK                   (0x000001FF)
/* Notes : TSP_TSI_FIFO_FREE_REG,TSP_TSO_FIFO_FREE_REG,TSP_DMAI_FIFO_FREE_REG
 *
 * bits
 * 8:0 bytes free in FIFO
 * All these FIFO's are 256 Bytes.
 */

/**************/
/* SMART CARD */
/**************/
/*****************************************************************************
 *
 *
 ****************************************************************************/
#define SMC_REVB_WORKAROUND   ISTRINITYREVB 

#define SMC_BASE                (ASX0_BASE + 0x20000)

#define CNXT_SMC_MAX_NUM_UNITS  3   
#define SMC_BANK_SIZE           0x1000

#define NUM_SMC_DATA            16

#define SMC_DATA_BASE(x)                     (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x100)
#define     SMC_DATA_DATA_MASK                                   0x000000FF
#define     SMC_DATA_DATA_SHIFT                                         0
#define     SMC_DATA_PARITY_MASK                                 0x00000100
#define     SMC_DATA_PARITY_SHIFT                                       8
#define     SMC_DATA_LAST_MASK                                   0x00000200
#define     SMC_DATA_LAST_SHIFT                                         9
#define SMC_CONV_REG(x)                      (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x00)
#define     SMC_CONV_SENSE_MASK                                  0x00000001
#define     SMC_CONV_SENSE_SHIFT                                        0
#define     SMC_CONV_ORDER_MASK                                  0x00000002
#define     SMC_CONV_ORDER_SHIFT                                        1
#define SMC_PARITY_REG(x)                    (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x04)
#define     SMC_PARITY_TXPARITY_MASK                             0x00000001
#define     SMC_PARITY_TXPARITY_SHIFT                                   0
#define     SMC_PARITY_ENABLETXNAK_MASK                          0x00000002
#define     SMC_PARITY_ENABLETXNAK_SHIFT                                1
#define     SMC_PARITY_RXPARITY_MASK                             0x00000004
#define     SMC_PARITY_RXPARITY_SHIFT                                   2
#define     SMC_PARITY_ENABLERXNAK_MASK                          0x00000008
#define     SMC_PARITY_ENABLERXNAK_SHIFT                                3
#define     SMC_PARITY_ENABLERX_DETECT_MASK                      0x00000010
#define     SMC_PARITY_ENABLERX_DETECT_SHIFT                            4
#define     SMC_PARITY_ENABLERX_REP_MASK                         0x00000020
#define     SMC_PARITY_ENABLERX_REP_SHIFT                               5
#define     SMC_PARITY_DISABLETX_GEN_MASK                        0x00000040
#define     SMC_PARITY_DISABLETX_GEN_SHIFT                              6
#define SMC_TXRETRY_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x08)
#define SMC_RXRETRY_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x0C)
#define     SMC_RETRY_RETRIES_MASK                               0x00000007
#define     SMC_RETRY_RETRIES_SHIFT                                     0
#define SMC_TXTIDE_REG(x)                    (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x10)
#define SMC_RXTIDE_REG(x)                    (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x18)
#define     SMC_TIDE_LEVEL_MASK                                  0x0000001F
#define     SMC_TIDE_LEVEL_SHIFT                                        0
#define SMC_TXCOUNT_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x14)
#define SMC_RXCOUNT_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x1C)
#define     SMC_COUNT_COUNT_MASK                                 0x0000001F
#define     SMC_COUNT_COUNT_SHIFT                                       0
#define SMC_RXTIME_REG(x)                    (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x20)
#define     SMC_RXTIME_CYCLES_MASK                               0x0000FFFF
#define     SMC_RXTIME_CYCLES_SHIFT                                     0
#define SMC_TERM_CTRL_REG(x)                 (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x24)
#define     SMC_TERM_CTRL_FLOW_CONTROL_MASK                      0x00000001
#define     SMC_TERM_CTRL_FLOW_CONTROL_SHIFT                            0
#define     SMC_TERM_CTRL_MODE_MASK                              0x00000008
#define     SMC_TERM_CTRL_MODE_SHIFT                                    3
#define     SMC_TERM_CTRL_STOPCLK_MASK                           0x00000010
#define     SMC_TERM_CTRL_STOPCLK_SHIFT                                 4
#define     SMC_TERM_CTRL_LOOPBACK_MASK                          0x00000080
#define     SMC_TERM_CTRL_LOOPBACK_SHIFT                                7
#define SMC_STABLE_REG(x)                    (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x28)
#define     SMC_STABLE_DEBOUNCECOUNT_MASK                        0x000FFFFF
#define     SMC_STABLE_DEBOUNCECOUNT_SHIFT                              0
#define SMC_ICC_CTRL_REG(x)                  (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x2C)
#define     SMC_ICC_CTRL_ACTIVATECARD_MASK                       0x00000001
#define     SMC_ICC_CTRL_ACTIVATECARD_SHIFT                             0
#define     SMC_ICC_CTRL_DEACTIVATECARD_MASK                     0x00000002
#define     SMC_ICC_CTRL_DEACTIVATECARD_SHIFT                           1
#define     SMC_ICC_CTRL_WARMRESET_MASK                          0x00000004
#define     SMC_ICC_CTRL_WARMRESET_SHIFT                                2
#define SMC_ICC_STAT_REG(x)                  (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x30)
#define     SMC_ICC_STAT_CARDPRESENT_MASK                        0x00000001
#define     SMC_ICC_STAT_CARDPRESENT_SHIFT                              0
#define     SMC_ICC_STAT_CARDPOWER_MASK                          0x00000002
#define     SMC_ICC_STAT_CARDPOWER_SHIFT                                1
#define     SMC_ICC_STAT_CARDRESET_MASK                          0x00000004
#define     SMC_ICC_STAT_CARDRESET_SHIFT                                2
#define SMC_ATIME_REG(x)                     (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x34)
#define SMC_DTIME_REG(x)                     (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x38)
#define SMC_ATRSTIME_REG(x)                  (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x3C)
#define SMC_ATRDTIME_REG(x)                  (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x40)
#define SMC_BLKTIME_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x44)
#define SMC_CHTIME_REG(x)                    (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x48)
#define     SMC_TIME_CYCLES_MASK                                 0xFFFFFFFF
#define     SMC_TIME_CYCLES_SHIFT                                       0
#define SMC_CLK_DIV_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x4C)
#define     SMC_CLK_DIV_DENOMINTOR_MASK                          0x0000FFFF
#define     SMC_CLK_DIV_DENOMINTOR_SHIFT                                0
#define     SMC_CLK_DIV_NUMERATOR_MASK                           0xFFFF0000
#define     SMC_CLK_DIV_NUMERATOR_SHIFT                                 16
#define SMC_FD_REG(x)                        (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x50)
#define     SMC_FD_D_VALUE_MASK                                  0x000000FF
#define     SMC_FD_D_VALUE_SHIFT                                        0
#define     SMC_FD_F_VALUE_MASK                                  0x00FFFF00
#define     SMC_FD_F_VALUE_SHIFT                                        8
#define SMC_CONFIG_REG(x)                    (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x54)
#define     SMC_CONFIG_VCC_VALUE_MASK                            0x00000001
#define     SMC_CONFIG_VCC_VALUE_SHIFT                                  0
#define     SMC_CONFIG_DETECT_POLARITY_MASK                      0x00000002
#define     SMC_CONFIG_DETECT_POLARITY_SHIFT                            1
#define     SMC_CONFIG_AUTO_DETECT_CONV_MASK                     0x00000004
#define     SMC_CONFIG_AUTO_DETECT_CONV_SHIFT                           2
#define SMC_CHGUARD_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x58)
#define SMC_BKGUARD_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x5C)
#define     SMC_GUARD_CYCLES_MASK                                0x000000FF
#define     SMC_GUARD_CYCLES_SHIFT                                      0
#define SMC_RESET_TIMER_REG(x)               (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x60)
#define     SMC_RESET_TIMER_MASK                                 0x0000FFFF
#define     SMC_RESET_TIMER_SHIFT                                       0
#define SMC_RAW_DAT_REG(x)                   (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x64)
#define     SMC_RAW_DATA_MASK                                    0x00000001
#define     SMC_RAW_DATA_SHIFT                                          0  
#define     SMC_RAW_CLOCK_MASK                                   0x00000002
#define     SMC_RAW_CLOCK_SHIFT                                         1  
#define     SMC_RAW_RESET_MASK                                   0x00000004
#define     SMC_RAW_RESET_SHIFT                                         2  
#define     SMC_RAW_DETECT_MASK                                  0x00000008
#define     SMC_RAW_DETECT_SHIFT                                        3  
#define SMC_INT_MASK_REG(x)                  (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x68)
#define SMC_INT_STAT_REG(x)                  (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x6C)
#define SMC_INT_QSTAT_REG(x)                 (SMC_BASE + ((x) * SMC_BANK_SIZE) + 0x70)
#define     SMC_INT_CARDIN_MASK                                  0x00000001
#define     SMC_INT_CARDIN_SHIFT                                        0  
#define     SMC_INT_CARDOUT_MASK                                 0x00000002
#define     SMC_INT_CARDOUT_SHIFT                                       1  
#define     SMC_INT_CARDPOWERED_MASK                             0x00000004
#define     SMC_INT_CARDPOWERED_SHIFT                                   2  
#define     SMC_INT_CARDUNPOWERED_MASK                           0x00000008
#define     SMC_INT_CARDUNPOWERED_SHIFT                                 3  
#define     SMC_INT_CARDONLINE_MASK                              0x00000010
#define     SMC_INT_CARDONLINE_SHIFT                                    4
#define     SMC_INT_CARDOFFLINE_MASK                             0x00000020
#define     SMC_INT_CARDOFFLINE_SHIFT                                   5
#define     SMC_INT_ATRSTARTTIMEOUT_MASK                         0x00000040
#define     SMC_INT_ATRSTARTTIMEOUT_SHIFT                               6
#define     SMC_INT_ATRDURATIONTIMEOUT_MASK                      0x00000080
#define     SMC_INT_ATRDURATIONTIMEOUT_SHIFT                            7
#define     SMC_INT_BLKRXTIMEOUT_MASK                            0x00000100
#define     SMC_INT_BLKRXTIMEOUT_SHIFT                                  8
#define     SMC_INT_CHARRXTIMEOUT_MASK                           0x00000200
#define     SMC_INT_CHARRXTIMEOUT_SHIFT                                 9
#define     SMC_INT_TXERROR_MASK                                 0x00000400
#define     SMC_INT_TXERROR_SHIFT                                      10
#define     SMC_INT_RXERROR_MASK                                 0x00000800
#define     SMC_INT_RXERROR_SHIFT                                      11
#define     SMC_INT_TXTIDE_MASK                                  0x00001000
#define     SMC_INT_TXTIDE_SHIFT                                       12
#define     SMC_INT_RXREAD_MASK                                  0x00002000
#define     SMC_INT_RXREAD_SHIFT                                       13

/* For Order */
#define SMC_ORDER_DIRECT  0
#define SMC_ORDER_INVERSE 1

/* For Sense */
#define SMC_SENSE_DIRECT  0
#define SMC_SENSE_INVERSE 1

#define SMC_PARITY_EVEN 0
#define SMC_PARITY_ODD  1

#define SMC_MODE_TX 1
#define SMC_MODE_RX 0

#define SMC_CARD_DETECT_SIGNAL_LOW  0
#define SMC_CARD_DETECT_SIGNAL_HIGH 1

/*******/
/* DMA */
/*******/

#define DMA_BASE                           (HSX_BASE + 0x20000)
#define DMA_CHANNEL_BASE                   (DMA_BASE + 0x100)
#define DMA_CHANNEL_BANK_SIZE              (0x100)
#define DMA_CHANNEL_CTRL_REG_OFFSET        (0x0)
#define DMA_CHANNEL_STATUS_REG_OFFSET      (0x4)
#define DMA_CHANNEL_INT_ENABLE_REG_OFFSET  (0x8)
#define DMA_CHANNEL_RECOVERY_REG_OFFSET    (0xC)
#define DMA_CHANNEL_SRC_ADDR_REG_OFFSET    (0x10)
#define DMA_CHANNEL_DST_ADDR_REG_OFFSET    (0x14)
#define DMA_CHANNEL_SRC_BASE_REG_OFFSET    (0x20)
#define DMA_CHANNEL_SRC_RUN_BUF_SIZE_REG_OFFSET (0x24)
#define DMA_CHANNEL_SRC_STRIDE_INT_REG_OFFSET   (0x28)
#define DMA_CHANNEL_SRC_NUM_STRIDES_REG_OFFSET  (0x2C)
#define DMA_CHANNEL_DEST_BASE_ADDR_REG_OFFSET   (0x30)
#define DMA_CHANNEL_DEST_RUN_BUF_SIZE_REG_OFFSET (0x34)
#define DMA_CHANNEL_DEST_STRIDE_INT_REG_OFFSET   (0x38)
#define DMA_CHANNEL_DEST_NUM_STRIDE_BUF_REG_OFFSET (0x3C)

/* General DMA registers and definitions */
#define DMA_CAPABILITY_REG                 (DMA_BASE + 0)
#define     DMA_CAP_CHANNELS_MASK          (0x00000007)
#define     DMA_CAP_CHANNELS_SHIFT         (0)     
#define DMA_INT_REG                        (DMA_BASE + 0x8)
#define     DMA_INT_CH3_INT_MASK           (0x00000008)
#define     DMA_INT_CH3_INT_SHIFT          (3)
#define     DMA_INT_CH2_INT_MASK           (0x00000004)
#define     DMA_INT_CH2_INT_SHIFT          (2)
#define     DMA_INT_CH1_INT_MASK           (0x00000002)
#define     DMA_INT_CH1_INT_SHIFT          (1)
#define     DMA_INT_CH0_INT_MASK           (0x00000001)
#define     DMA_INT_CH0_INT_SHIFT          (0)
#define DMA_REQSTAT_REG                    (DMA_BASE + 0xC)
#define     DMA_REQSTAT_MASK               (0xFFFFFFFF)
#define     DMA_REQSTAT_SHIFT              (0)

/* DMA channel specific macros and definitions */
#define DMA_CTRL_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_CTRL_REG_OFFSET)
#define     DMA_CTRL_PACKET_SIZE_MASK      (0xFF000000)
#define     DMA_CTRL_PACKET_SIZE_SHIFT     (24)
#define     DMA_CTRL_DMA_REQUEST_MASK      (0x00FF0000)
#define     DMA_CTRL_DMA_REQUEST_SHIFT     (16)
/* Todo defines for which periferals */
#define     DMA_CTRL_INC_DEST_ADDR_MASK    (0x00000200)
#define     DMA_CTRL_INC_DEST_ADDR_SHIFT   (9)
#define         DMA_INC_DEST_ADDR          (DMA_CTRL_INC_DEST_ADDR_MASK)
#define     DMA_CTRL_INC_SRC_ADDR_MASK     (0x00000100)
#define     DMA_CTRL_INC_SRC_ADDR_SHIFT    (8)
#define         DMA_INC_SRC_ADDR           (DMA_CTRL_INC_SRC_ADDR_MASK)
#define     DMA_CTRL_DEST_XFER_SIZE_MASK   (0x000000C0)
#define     DMA_CTRL_DEST_XFER_SIZE_SHIFT  (6)
#define         DMA_XFER_SIZE_BYTE         (0)
#define         DMA_XFER_SIZE_HALF         (1)
#define         DMA_XFER_SIZE_WORD         (2)
#define     DMA_CTRL_SRC_XFER_SIZE_MASK    (0x00000030)
#define     DMA_CTRL_SRC_XFER_SIZE_SHIFT   (4)
#define     DMA_CTRL_XFER_MODE_MASK        (0x00000008)
#define     DMA_CTRL_XFER_MODE_SHIFT       (3)
#define         DMA_XFER_MODE_STOP         (1) /* not sure */
#define         DMA_XFER_MODE_NO_STOP      (0) /* not sure */
#define     DMA_CTRL_PREEMPT_MASK          (0x00000004)
#define     DMA_CTRL_PREEMPT_SHIFT         (2)
#define         DMA_PREEMPT_ENABLE         (1)
#define         DMA_PREEMPT_DISABLE        (0)
#define     DMA_CTRL_ENABLE_MASK           (0x00000001)
#define     DMA_CTRL_ENABLE_SHIFT          (0)
#define         DMA_ENABLE                 (1)
#define         DMA_DISABLE                (0)

#define DMA_STATUS_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_STATUS_REG_OFFSET)
#define     DMA_STATUS_REG_STATUS_MASK     (0x0000007F)
#define     DMA_STATUS_REG_STATUS_SHIFT    (0)
#define     DMA_STATUS_DMA_READ_ERROR      (1<<6)
#define     DMA_STATUS_DMA_WRITE_ERROR     (1<<5)
#define     DMA_STATUS_DMA_DEST_BUFF_INT   (1<<4)
#define     DMA_STATUS_DMA_SRC_BUFF_INT    (1<<3)
#define     DMA_STATUS_DMA_DEST_BUFF_FULL  (1<<2)
#define     DMA_STATUS_DMA_SRC_BUFF_EMPTY  (1<<1)
#define     DMA_STATUS_DMA_ACTIVE          (1<<0)

#define DMA_INT_ENABLE_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_INT_ENABLE_REG_OFFSET)
#define     DMA_INT_ENABLE_REG_INTS_MASK   (0x0000007F)
#define     DMA_INT_ENABLE_REG_INTS_SHIFT  (0)
#define     DMA_INT_ENABLE_DMA_READ_ERROR      (1<<6)
#define     DMA_INT_ENABLE_DMA_WRITE_ERROR     (1<<5)
#define     DMA_INT_ENABLE_DMA_DEST_BUFF_INT   (1<<4)
#define     DMA_INT_ENABLE_DMA_SRC_BUFF_INT    (1<<3)
#define     DMA_INT_ENABLE_DMA_DEST_BUFF_FULL  (1<<2)
#define     DMA_INT_ENABLE_DMA_SRC_BUFF_EMPTY  (1<<1)
#define     DMA_INT_ENABLE_DMA_ACTIVE          (1<<0)

#define DMA_RECOVERY_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_RECOVERY_REG_OFFSET)

#define DMA_SRC_ADDR_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_SRC_ADDR_REG_OFFSET)

#define DMA_DST_ADDR_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_DST_ADDR_REG_OFFSET)

#define DMA_SRC_BASE_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_SRC_BASE_REG_OFFSET)

#define DMA_SRC_RUN_BUF_SIZE_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_SRC_RUN_BUF_SIZE_REG_OFFSET)

#define DMA_SRC_STRIDE_INT_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_SRC_STRIDE_INT_REG_OFFSET)

#define DMA_SRC_NUM_STRIDES_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_SRC_NUM_STRIDES_REG_OFFSET)

#define DMA_DEST_BASE_ADDR_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_DEST_BASE_ADDR_REG_OFFSET)

#define DMA_DEST_RUN_BUF_SIZE_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_DEST_RUN_BUF_SIZE_REG_OFFSET)

#define DMA_DEST_STRIDE_INT_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_DEST_STRIDE_INT_REG_OFFSET)

#define DMA_DEST_NUM_STRIDE_BUF_REG_CH(ch) (DMA_CHANNEL_BASE + ((ch) * DMA_CHANNEL_BANK_SIZE) + DMA_CHANNEL_DEST_NUM_STRIDE_BUF_REG_OFFSET)


/********/
/* SATA */
/********/

#define SAT_BASE                                   (HSX_BASE + 0x200000)
#define SAT_DMA_CONFIG_BASE                        (SAT_BASE)
#define SAT_BASE_CH0_START                         (SAT_BASE + 0x100)

/* tx_ch_mode rx_ch_mode */
#define SAT_DMA_CH_MODE_TX_REG                     (SAT_DMA_CONFIG_BASE + 0x00)
#define SAT_DMA_CH_MODE_RX_REG                     (SAT_DMA_CH_MODE_TX_REG + 0x80)
#define     SAT_DMA_CH_MODE_GO_MASK                                   0x8000
#define     SAT_DMA_CH_MODE_GO_SHIFT                                      15
#define     SAT_DMA_CH_MODE_GO                                       (1<<15)
#define     SAT_DMA_CH_MODE_ABORT_MASK                                0x4000
#define     SAT_DMA_CH_MODE_ABORT_SHIFT                                   14
#define     SAT_DMA_CH_MODE_ABORT                                    (1<<14)
#define     SAT_DMA_CH_MODE_HALT_MASK                                 0x2000
#define     SAT_DMA_CH_MODE_HALT_SHIFT                                    13
#define     SAT_DMA_CH_MODE_HALT                                     (1<<13)
#define     SAT_DMA_CH_MODE_INT_ENABLE_MASK                           0x0080
#define     SAT_DMA_CH_MODE_INT_ENABLE_SHIFT                               7
#define     SAT_DMA_CH_MODE_INT_ENABLE_ENABLED                        (1<<7)
#define     SAT_DMA_CH_MODE_INT_ENABLE_DISABLED                       (0<<7)
#define     SAT_DMA_CH_MODE_ABORT_INT_ENABLE_MASK                     0x0040
#define     SAT_DMA_CH_MODE_ABORT_INT_ENABLE_SHIFT                         6
#define     SAT_DMA_CH_MODE_ABORT_INT_ENABLE_ENABLED                  (1<<6)
#define     SAT_DMA_CH_MODE_ABORT_INT_ENABLE_DISABLED                 (0<<6)
#define     SAT_DMA_CH_MODE_HALT_INT_ENABLE_MASK                      0x0020
#define     SAT_DMA_CH_MODE_HALT_INT_ENABLE_SHIFT                          5
#define     SAT_DMA_CH_MODE_HALT_INT_ENABLE_ENABLED                   (1<<5)
#define     SAT_DMA_CH_MODE_HALT_INT_ENABLE_DISABLED                  (0<<5)
#define     SAT_DMA_CH_MODE_MODE_MASK                                 0x0008
#define     SAT_DMA_CH_MODE_MODE_SHIFT                                     3
#define     SAT_DMA_CH_MODE_MODE_ONLY_BD0                             (0<<3)
#define     SAT_DMA_CH_MODE_MODE_BD0_AND_BD1                          (1<<3)
#define     SAT_DMA_CH_MODE_BURST_SIZE_MASK                           0x0007
#define     SAT_DMA_CH_MODE_BURST_SIZE_SHIFT                               0
#define     SAT_DMA_CH_MODE_BURST_4_BEAT                              (0<<0)
#define     SAT_DMA_CH_MODE_BURST_8_BEAT                              (1<<0)
#define     SAT_DMA_CH_MODE_BURST_16_BEAT                             (2<<0)
#define     SAT_DMA_CH_MODE_BURST_24_BEAT                             (3<<0)
#define     SAT_DMA_CH_MODE_BURST_32_BEAT                             (4<<0)
#define     SAT_DMA_CH_MODE_BURST_64_BEAT                             (5<<0)
#define     SAT_DMA_CH_MODE_BURST_128_BEAT                            (6<<0)
#define     SAT_DMA_CH_MODE_BURST_256_BEAT                            (7<<0)

/* tx_b0_mode, tx_b0_al, tx_b0_ah, tx_b0_size */
/* rx_b0_mode, rx_b0_al, rx_b0_ah, rx_b0_size */
#define SAT_DMA_B0_MODE_TX_REG                     (SAT_DMA_CONFIG_BASE + 0x08)
#define SAT_DMA_B0_MODE_RX_REG                     (SAT_DMA_B0_MODE_TX_REG + 0x80)
#define     SAT_DMA_B0_MODE_EOP_MASK                                     0x0002
#define     SAT_DMA_B0_MODE_EOP_SHIFT                                         1
#define     SAT_DMA_B0_MODE_EOP                                          (1<<1)
#define     SAT_DMA_B0_MODE_ENABLE_MASK                                  0x0001
#define     SAT_DMA_B0_MODE_ENABLE_SHIFT                                      0
#define     SAT_DMA_B0_MODE_ENABLED                                      (1<<0)
#define     SAT_DMA_B0_MODE_INUSE                                        (1<<0)
#define     SAT_DMA_B0_MODE_DISABLED                                     (0<<0)
#define     SAT_DMA_B0_MODE_FREE                                         (0<<0)
#define SAT_DMA_B0_ADR_TX_REG                      (SAT_DMA_CONFIG_BASE + 0x10)
#define SAT_DMA_B0_ADR_RX_REG                      (SAT_DMA_B0_ADR_TX_REG + 0x80)
#define SAT_DMA_B0_ADL_TX_REG                      (SAT_DMA_CONFIG_BASE + 0x10)
#define SAT_DMA_B0_ADL_RX_REG                      (SAT_DMA_B0_ADL_TX_REG + 0x80)
#define SAT_DMA_B0_ADH_TX_REG                      (SAT_DMA_CONFIG_BASE + 0x12)
#define SAT_DMA_B0_ADH_RX_REG                      (SAT_DMA_B0_ADH_TX_REG + 0x80)
#define SAT_DMA_B0_SIZE_TX_REG                     (SAT_DMA_CONFIG_BASE + 0x18)
#define SAT_DMA_B0_SIZE_RX_REG                     (SAT_DMA_B0_SIZE_TX_REG + 0x80)

/* tx_b1_mode, tx_b1_al, tx_b1_ah, tx_b1_size */
/* rx_b1_mode, rx_b1_al, rx_b1_ah, rx_b1_size */
#define SAT_DMA_B1_MODE_TX_REG                     (SAT_DMA_CONFIG_BASE + 0x20)
#define SAT_DMA_B1_MODE_RX_REG                     (SAT_DMA_B1_MODE_TX_REG + 0x80)
#define     SAT_DMA_B1_MODE_EOP_MASK                                     0x0002
#define     SAT_DMA_B1_MODE_EOP_SHIFT                                         1
#define     SAT_DMA_B1_MODE_EOP                                          (1<<1)
#define     SAT_DMA_B1_MODE_ENABLE_MASK                                  0x0001
#define     SAT_DMA_B1_MODE_ENABLE_SHIFT                                      0
#define     SAT_DMA_B1_MODE_ENABLED                                      (1<<0)
#define     SAT_DMA_B1_MODE_INUSE                                        (1<<0)
#define     SAT_DMA_B1_MODE_DISABLED                                     (0<<0)
#define     SAT_DMA_B1_MODE_FREE                                         (0<<0)
#define SAT_DMA_B1_ADR_TX_REG                      (SAT_DMA_CONFIG_BASE + 0x28)
#define SAT_DMA_B1_ADR_RX_REG                      (SAT_DMA_B1_ADR_TX_REG + 0x80)
#define SAT_DMA_B1_ADL_TX_REG                      (SAT_DMA_CONFIG_BASE + 0x28)
#define SAT_DMA_B1_ADL_RX_REG                      (SAT_DMA_B1_ADL_TX_REG + 0x80)
#define SAT_DMA_B1_ADH_TX_REG                      (SAT_DMA_CONFIG_BASE + 0x2A)
#define SAT_DMA_B1_ADH_RX_REG                      (SAT_DMA_B1_ADH_TX_REG + 0x80)
#define SAT_DMA_B1_SIZE_TX_REG                     (SAT_DMA_CONFIG_BASE + 0x30)
#define SAT_DMA_B1_SIZE_RX_REG                     (SAT_DMA_B1_SIZE_TX_REG + 0x80)

/* tx_ch_sts rx_ch_sts */
#define SAT_DMA_CH_STATUS_TX_REG                   (SAT_DMA_CONFIG_BASE + 0x38)
#define SAT_DMA_CH_STATUS_RX_REG                   (SAT_DMA_CH_STATUS_TX_REG + 0x80)
#define     SAT_DMA_CH_STATUS_ABORT_INT_ACK_MASK                         0x0040
#define     SAT_DMA_CH_STATUS_ABORT_INT_ACK_SHIFT                             6
#define     SAT_DMA_CH_STATUS_ABORT_INT_ACK_STILLACTIVE                  (0<<6)
#define     SAT_DMA_CH_STATUS_ABORT_INT_ACK_ABORTED                      (1<<6)
#define     SAT_DMA_CH_STATUS_ABORT_INT_ACK_CLEAR                        (1<<6)
#define     SAT_DMA_CH_STATUS_HALT_INT_ACK_MASK                          0x0020
#define     SAT_DMA_CH_STATUS_HALT_INT_ACK_SHIFT                              5
#define     SAT_DMA_CH_STATUS_HALT_INT_ACK_STILLACTIVE                   (0<<5)
#define     SAT_DMA_CH_STATUS_HALT_INT_ACK_HALTED                        (1<<5)
#define     SAT_DMA_CH_STATUS_HALT_INT_ACK_CLEAR                         (1<<5)
#define     SAT_DMA_CH_STATUS_B1_EOP_DONE_MASK                           0x0010
#define     SAT_DMA_CH_STATUS_B1_EOP_DONE_SHIFT                               4
#define     SAT_DMA_CH_STATUS_B1_EOP_DONE                                (1<<4)
#define     SAT_DMA_CH_STATUS_B1_EOP_CLEAR                               (1<<4)
#define     SAT_DMA_CH_STATUS_B1_DONE_MASK                               0x0008
#define     SAT_DMA_CH_STATUS_B1_DONE_SHIFT                                   3
#define     SAT_DMA_CH_STATUS_B1_DONE                                    (1<<3)
#define     SAT_DMA_CH_STATUS_B1_CLEAR                                   (1<<3)
#define     SAT_DMA_CH_STATUS_B1_INUSE                                   (0<<3)
#define     SAT_DMA_CH_STATUS_B0_EOP_DONE_MASK                           0x0004
#define     SAT_DMA_CH_STATUS_B0_EOP_DONE_SHIFT                               2
#define     SAT_DMA_CH_STATUS_B0_EOP_DONE                                (1<<2)
#define     SAT_DMA_CH_STATUS_B0_EOP_CLEAR                               (1<<2)
#define     SAT_DMA_CH_STATUS_B0_DONE_MASK                               0x0002
#define     SAT_DMA_CH_STATUS_B0_DONE_SHIFT                                   1
#define     SAT_DMA_CH_STATUS_B0_DONE                                    (1<<1)
#define     SAT_DMA_CH_STATUS_B0_CLEAR                                   (1<<1)
#define     SAT_DMA_CH_STATUS_B0_INUSE                                   (0<<1)
#define     SAT_DMA_CH_STATUS_ACTIVE_BUFFER_MASK                         0x0001
#define     SAT_DMA_CH_STATUS_ACTIVE_BUFFER_SHIFT                             0
#define     SAT_DMA_CH_STATUS_ACTIVE_BUFFER_B0                           (0<<0)
#define     SAT_DMA_CH_STATUS_ACTIVE_BUFFER_B1                           (1<<0)

/* CH0SBREG1 -- CH0SBREG9 */
#define SAT_CH0_SB1_REG                            (SAT_BASE_CH0_START + 0x000)
#define SAT_CH0_SB2_REG                            (SAT_BASE_CH0_START + 0x008)
#define SAT_CH0_SB3_REG                            (SAT_BASE_CH0_START + 0x010)
#define SAT_CH0_SB4_REG                            (SAT_BASE_CH0_START + 0x018)
#define SAT_CH0_SB5_REG                            (SAT_BASE_CH0_START + 0x020)
#define SAT_CH0_SB6_REG                            (SAT_BASE_CH0_START + 0x028)
#define SAT_CH0_SB7_REG                            (SAT_BASE_CH0_START + 0x030)
#define SAT_CH0_SB8_REG                            (SAT_BASE_CH0_START + 0x038)
#define SAT_CH0_SB9_REG                            (SAT_BASE_CH0_START + 0x040)

#define SAT_CH0_SB_DATA_REG                        SAT_CH0_SB1_REG
#define SAT_CH0_SB_FEATURES_REG                    SAT_CH0_SB2_REG
#define SAT_CH0_SB_ERROR_REG                       SAT_CH0_SB2_REG
#define SAT_CH0_SB_SECTOR_COUNT_REG                SAT_CH0_SB3_REG
#define SAT_CH0_SB_SECTOR_NUM_REG                  SAT_CH0_SB4_REG
#define SAT_CH0_SB_LBA_LOW_REG                     SAT_CH0_SB4_REG
#define SAT_CH0_SB_CYL_LOW_REG                     SAT_CH0_SB5_REG
#define SAT_CH0_SB_LBA_MID_REG                     SAT_CH0_SB5_REG
#define SAT_CH0_SB_CYL_HIGH_REG                    SAT_CH0_SB6_REG
#define SAT_CH0_SB_LBA_HIGH_REG                    SAT_CH0_SB6_REG
#define SAT_CH0_SB_DEV_HEAD_REG                    SAT_CH0_SB7_REG
#define SAT_CH0_SB_DEVICE_REG                      SAT_CH0_SB7_REG
#define SAT_CH0_SB_COMMAND_REG                     SAT_CH0_SB8_REG
#define SAT_CH0_SB_STATUS_REG                      SAT_CH0_SB8_REG
#define SAT_CH0_SB_ASTATUS_REG                     SAT_CH0_SB9_REG
#define SAT_CH0_SB_DEVICE_CONTROL_REG              SAT_CH0_SB9_REG

/* CH0DMAREQWMREG */
#define SAT_CH0_DMA_REQWM_REG                      (SAT_BASE_CH0_START + 0x048)
#define     SAT_CH0_DMA_REQWM_MASK                                   0x000001FF
#define     SAT_CH0_DMA_REQWM_SHIFT                                           0
#define     SAT_CH0_DMA_REQWM_DEFAULT                                     0x0FF

/* CH0FISTXWMREG */
#define SAT_CH0_FIS_TXWM_REG                       (SAT_BASE_CH0_START + 0x050)
#define     SAT_CH0_FIS_TXWM_MASK                                    0x000001FF
#define     SAT_CH0_FIS_TXWM_SHIFT                                            0
#define     SAT_CH0_FIS_TXWM_DEFAULT                                      0x0FF
/* CH0PIOSTSWMREG */
#define SAT_CH0_PIO_STSWM_REG                      (SAT_BASE_CH0_START + 0x058)
#define     SAT_CH0_PIO_STSWM_MASK                                   0x000001FF
#define     SAT_CH0_PIO_STSWM_SHIFT                                           0
#define     SAT_CH0_PIO_STSWM_DEFAULT                                     0x0FF

/* BISTFISREG1 */
#define SAT_CH0_FIS_BIST1_REG                      (SAT_BASE_CH0_START + 0x060)
#define     SAT_CH0_FIS_BIST1_FE_VENDSPCLB_MASK                          0x0001
#define     SAT_CH0_FIS_BIST1_FE_VENDSPCLB_SHIFT                              0
#define     SAT_CH0_FIS_BIST1_FE_TXPRIMITIVES_MASK                       0x0004
#define     SAT_CH0_FIS_BIST1_FE_TXPRIMITIVES_SHIFT                           2
#define     SAT_CH0_FIS_BIST1_FE_ANALOGLB_MASK                           0x0008
#define     SAT_CH0_FIS_BIST1_FE_ANALOGLB_SHIFT                               3
#define     SAT_CH0_FIS_BIST1_FE_RETIMEDLB_MASK                          0x0010
#define     SAT_CH0_FIS_BIST1_FE_RETIMEDLB_SHIFT                              4
#define     SAT_CH0_FIS_BIST1_FE_SCRAMBLEBYPASS_MASK                     0x0020
#define     SAT_CH0_FIS_BIST1_FE_SCRAMBLEBYPASS_SHIFT                         5
#define     SAT_CH0_FIS_BIST1_FE_ALIGNBYPASS_MASK                        0x0040
#define     SAT_CH0_FIS_BIST1_FE_ALIGNBYPASS_SHIFT                            6
#define     SAT_CH0_FIS_BIST1_FE_TX_MASK                                 0x0080
#define     SAT_CH0_FIS_BIST1_FE_TX_SHIFT                                     7

/* BISTFISREG2 */
#define SAT_CH0_FIS_BIST2_REG                      (SAT_BASE_CH0_START + 0x068)
#define     SAT_CH0_FIS_BIST2_DWORD0_LSW_MASK                            0xFFFF
#define     SAT_CH0_FIS_BIST2_DWORD0_LSW_SHIFT                                0
#define     SAT_CH0_FIS_BIST2_DWORD0_LSW_DEFAULT                         0x0000

/* BISTFISREG3 */
#define SAT_CH0_FIS_BIST3_REG                      (SAT_BASE_CH0_START + 0x070)
#define     SAT_CH0_FIS_BIST3_DWORD0_MSW_MASK                            0xFFFF
#define     SAT_CH0_FIS_BIST3_DWORD0_MSW_SHIFT                                0
#define     SAT_CH0_FIS_BIST3_DWORD0_MSW_DEFAULT                         0x0000

/* BISTFISREG4 */
#define SAT_CH0_FIS_BIST4_REG                      (SAT_BASE_CH0_START + 0x078)
#define     SAT_CH0_FIS_BIST4_DWORD1_LSW_MASK                            0xFFFF
#define     SAT_CH0_FIS_BIST4_DWORD1_LSW_SHIFT                                0
#define     SAT_CH0_FIS_BIST4_DWORD1_LSW_DEFAULT                         0x0000

/* BISTFISREG5 */
#define SAT_CH0_FIS_BIST5_REG                      (SAT_BASE_CH0_START + 0x080)
#define     SAT_CH0_FIS_BIST5_DWORD1_MSW_MASK                            0xFFFF
#define     SAT_CH0_FIS_BIST5_DWORD1_MSW_SHIFT                                0
#define     SAT_CH0_FIS_BIST5_DWORD1_MSW_DEFAULT                         0x0000

/* DMASETUPREG1 */
#define SAT_CH0_DMA_SETUP1_REG                     (SAT_BASE_CH0_START + 0x088)
#define     SAT_CH0_DMA_SETUP1_FPDMA_ENDINTR_MASK                        0x0040
#define     SAT_CH0_DMA_SETUP1_FPDMA_ENDINTR_SHIFT                            6
#define         SAT_CH0_DMA_SETUP1_FPDMA_ENDINTR_ENABLE                  (1<<6)
#define         SAT_CH0_DMA_SETUP1_FPDMA_ENDINTR_DISABLE                 (0<<6)
#define     SAT_CH0_DMA_SETUP1_FPDMA_DIR_MASK                            0x0020
#define     SAT_CH0_DMA_SETUP1_FPDMA_DIR_SHIFT                                5
#define         SAT_CH0_DMA_SETUP1_FPDMA_DIR_HOST2DEV                    (1<<5)
#define         SAT_CH0_DMA_SETUP1_FPDMA_DIR_DEV2HOST                    (0<<5)

/* DMASETUPREG2 */
#define SAT_CH0_DMA_SETUP2_REG                     (SAT_BASE_CH0_START + 0x090)
#define     SAT_CH0_DMA_SETUP2_ADDRESS0_LSW_MASK                         0xFFFF
#define     SAT_CH0_DMA_SETUP2_ADDRESS0_LSW_SHIFT                             0
#define     SAT_CH0_DMA_SETUP2_ADDRESS0_LSW_DEFAULT                      0x0000

/* DMASETUPREG3 */
#define SAT_CH0_DMA_SETUP3_REG                     (SAT_BASE_CH0_START + 0x098)
#define     SAT_CH0_DMA_SETUP3_ADDRESS0_MSW_MASK                         0xFFFF
#define     SAT_CH0_DMA_SETUP3_ADDRESS0_MSW_SHIFT                             0
#define     SAT_CH0_DMA_SETUP3_ADDRESS0_MSW_DEFAULT                      0x0000

/* DMASETUPREG4 */
#define SAT_CH0_DMA_SETUP4_REG                     (SAT_BASE_CH0_START + 0x0A0)
#define     SAT_CH0_DMA_SETUP4_ADDRESS1_LSW_MASK                         0xFFFF
#define     SAT_CH0_DMA_SETUP4_ADDRESS1_LSW_SHIFT                             0
#define     SAT_CH0_DMA_SETUP4_ADDRESS1_LSW_DEFAULT                      0x0000

/* DMASETUPREG5 */
#define SAT_CH0_DMA_SETUP5_REG                     (SAT_BASE_CH0_START + 0x0A8)
#define     SAT_CH0_DMA_SETUP5_ADDRESS1_MSW_MASK                         0xFFFF
#define     SAT_CH0_DMA_SETUP5_ADDRESS1_MSW_SHIFT                             0
#define     SAT_CH0_DMA_SETUP5_ADDRESS1_MSW_DEFAULT                      0x0000

/* DMASETUPREG6 */
#define SAT_CH0_DMA_SETUP6_REG                     (SAT_BASE_CH0_START + 0x0B0)
#define     SAT_CH0_DMA_SETUP6_OFFSET_LSW_MASK                           0xFFFF
#define     SAT_CH0_DMA_SETUP6_OFFSET_LSW_SHIFT                               0
#define     SAT_CH0_DMA_SETUP6_OFFSET_LSW_DEFAULT                        0x0000

/* DMASETUPREG7 */
#define SAT_CH0_DMA_SETUP7_REG                     (SAT_BASE_CH0_START + 0x0B8)
#define     SAT_CH0_DMA_SETUP7_OFFSET_MSW_MASK                           0xFFFF
#define     SAT_CH0_DMA_SETUP7_OFFSET_MSW_SHIFT                               0
#define     SAT_CH0_DMA_SETUP7_OFFSET_MSW_DEFAULT                        0x0000

/* DMASETUPREG8 */
#define SAT_CH0_DMA_SETUP8_REG                     (SAT_BASE_CH0_START + 0x0C0)
#define     SAT_CH0_DMA_SETUP8_XFRCNT_LSW_MASK                           0xFFFF
#define     SAT_CH0_DMA_SETUP8_XFRCNT_LSW_SHIFT                               0
#define     SAT_CH0_DMA_SETUP8_XFRCNT_LSW_DEFAULT                        0x0000

/* DMASETUPREG9 */
#define SAT_CH0_DMA_SETUP9_REG                     (SAT_BASE_CH0_START + 0x0C8)
#define     SAT_CH0_DMA_SETUP9_XFRCNT_MSW_MASK                           0xFFFF
#define     SAT_CH0_DMA_SETUP9_XFRCNT_MSW_SHIFT                               0
#define     SAT_CH0_DMA_SETUP9_XFRCNT_MSW_DEFAULT                        0x0000

/* TXFISREQREG */
#define SAT_CH0_FIS_TXREQ_REG                      (SAT_BASE_CH0_START + 0x0D0)
#define     SAT_CH0_FIS_TXREQ_DMASETUP_MASK                              0x0002
#define     SAT_CH0_FIS_TXREQ_DMASETUP_SHIFT                                  1
#define     SAT_CH0_FIS_TXREQ_BIST_MASK                                  0x0001
#define     SAT_CH0_FIS_TXREQ_BIST_SHIFT                                      0

/* BISTMODECTRLREG */
#define SAT_CH0_BIST_CONTROL_REG                   (SAT_BASE_CH0_START + 0x0D8)
#define     SAT_CH0_BIST_CONTROL_HOSTACCESS_MASK                         0x0001
#define     SAT_CH0_BIST_CONTROL_HOSTACCESS_SHIFT                             0
#define     SAT_CH0_BIST_CONTROL_LOADING_MASK                            0x0002
#define     SAT_CH0_BIST_CONTROL_LOADING_SHIFT                                1
#define     SAT_CH0_BIST_CONTROL_VALIDMODE_MASK                          0x0004
#define     SAT_CH0_BIST_CONTROL_VALIDMODE_SHIFT                              2
#define         SAT_CH0_BIST_CONTROL_VALIDMODE                           (1<<2)
#define     SAT_CH0_BIST_CONTROL_INVALIDMODE_MASK                        0x0008
#define     SAT_CH0_BIST_CONTROL_INVALIDMODE_SHIFT                            3
#define         SAT_CH0_BIST_CONTROL_INVALIDMODE                         (1<<3)
#define     SAT_CH0_BIST_CONTROL_FISRCVD_MASK                            0x0010
#define     SAT_CH0_BIST_CONTROL_FISRCVD_SHIFT                                4
#define         SAT_CH0_BIST_CONTROL_FISRCVD_CLEAR                       (1<<4)

/* FPDMACTRLREG */
#define SAT_CH0_FPDMA_CONTROL_REG                  (SAT_BASE_CH0_START + 0x0E0)
#define     SAT_CH0_FPDMA_CONTROL_HOSTACCESS_MASK                        0x0001
#define     SAT_CH0_FPDMA_CONTROL_HOSTACCESS_SHIFT                            0
#define     SAT_CH0_FPDMA_CONTROL_LOADING_MASK                           0x0002
#define     SAT_CH0_FPDMA_CONTROL_LOADING_SHIFT                               1
#define     SAT_CH0_FPDMA_CONTROL_VALIDDMA_MASK                          0x0004
#define     SAT_CH0_FPDMA_CONTROL_VALIDDMA_SHIFT                              2
#define         SAT_CH0_FPDMA_CONTROL_VALIDDMA                           (1<<2)
#define     SAT_CH0_FPDMA_CONTROL_INVALIDDMA_MASK                        0x0008
#define     SAT_CH0_FPDMA_CONTROL_INVALIDDMA_SHIFT                            3
#define         SAT_CH0_FPDMA_CONTROL_INVALIDDMA                         (1<<3)
#define     SAT_CH0_FPDMA_CONTROL_DMARCVD_MASK                           0x0010
#define     SAT_CH0_FPDMA_CONTROL_DMARCVD_SHIFT                               4
#define         SAT_CH0_FPDMA_CONTROL_DMARCVD_CLEAR                      (1<<4)

/* FISTXRTRYREG */
#define SAT_CH0_FIS_TX_RETRY_REG                   (SAT_BASE_CH0_START + 0x0E8)
#define     SAT_CH0_FIS_TX_RETRY_ENABLE_MASK                             0x0001
#define     SAT_CH0_FIS_TX_RETRY_ENABLE_SHIFT                                 0
#define         SAT_CH0_FIS_TX_RETRY_ENABLED                             (1<<0)
#define         SAT_CH0_FIS_TX_RETRY_DISABLED                            (0<<0)
#define     SAT_CH0_FIS_TX_RETRY_STATUS_MASK                             0x0002
#define     SAT_CH0_FIS_TX_RETRY_STATUS_SHIFT                                 1

/* DATTSFRCTRLREG */
#define SAT_CH0_DATA_XFER_CONTROL_REG              (SAT_BASE_CH0_START + 0x0F0)
#define     SAT_CH0_DATA_XFER_CONTROL_ABORTRX_MASK                       0x0001
#define     SAT_CH0_DATA_XFER_CONTROL_ABORTRX_SHIFT                           0
#define         SAT_CH0_DATA_XFER_CONTROL_ABORTRX                        (1<<0)

/* FIFCTRLREG */
#define SAT_CH0_FIFO_CONTROL_REG                   (SAT_BASE_CH0_START + 0x0F8)
#define     SAT_CH0_FIFO_CONTROL_FLUSHTX_MASK                            0x0001
#define     SAT_CH0_FIFO_CONTROL_FLUSHTX_SHIFT                                0
#define         SAT_CH0_FIFO_CONTROL_FLUSHTX                             (1<<0)
#define     SAT_CH0_FIFO_CONTROL_FLUSHRX_MASK                            0x0002
#define     SAT_CH0_FIFO_CONTROL_FLUSHRX_SHIFT                                1
#define         SAT_CH0_FIFO_CONTROL_FLUSHRX                             (1<<1)

/* FIFOSTATREG */
#define SAT_CH0_FIFO_STATUS_REG                    (SAT_BASE_CH0_START + 0x100)
#define     SAT_CH0_FIFO_STATUS_TXFIFOFULL_MASK                          0x8000
#define     SAT_CH0_FIFO_STATUS_TXFIFOFULL_SHIFT                             15
#define         SAT_CH0_FIFO_STATUS_TXFIFOFULL                          (1<<15)
#define     SAT_CH0_FIFO_STATUS_TXFIFOCOUNT_MASK                         0x3F00
#define     SAT_CH0_FIFO_STATUS_TXFIFOCOUNT_SHIFT                             8
#define     SAT_CH0_FIFO_STATUS_RXFIFOEMPTY_MASK                           0x80
#define     SAT_CH0_FIFO_STATUS_RXFIFOEMPTY_SHIFT                             7
#define         SAT_CH0_FIFO_STATUS_RXFIFOEMPTY                          (1<<7)
#define     SAT_CH0_FIFO_STATUS_RXFIFOCOUNT_MASK                           0x3F
#define     SAT_CH0_FIFO_STATUS_RXFIFOCOUNT_SHIFT                             0

/* HOLDCFGREG */
#define SAT_CH0_HOLD_CONFIG_REG                    (SAT_BASE_CH0_START + 0x108)
#define     SAT_CH0_HOLD_CONFIG_THRESHOLD_MASK                             0xFF
#define     SAT_CH0_HOLD_CONFIG_THRESHOLD_SHIFT                               0

/* SIENBREG1 */
#define SAT_CH0_INT_ENABLE_REG                     (SAT_BASE_CH0_START + 0x110)
#define     SAT_CH0_INT_ENABLE_PHYRDYCHNG_MASK                           0x0001
#define     SAT_CH0_INT_ENABLE_PHYRDYCHNG_SHIFT                               0
#define     SAT_CH0_INT_ENABLE_PHYINTERR_MASK                            0x0002
#define     SAT_CH0_INT_ENABLE_PHYINTERR_SHIFT                                1
#define     SAT_CH0_INT_ENABLE_COMWAKDET_MASK                            0x0004
#define     SAT_CH0_INT_ENABLE_COMWAKDET_SHIFT                                2
#define     SAT_CH0_INT_ENABLE_CRCERRRCVD_MASK                           0x0008
#define     SAT_CH0_INT_ENABLE_CRCERRRCVD_SHIFT                               3
#define     SAT_CH0_INT_ENABLE_HSKERRRCVD_MASK                           0x0010
#define     SAT_CH0_INT_ENABLE_HSKERRRCVD_SHIFT                               4
#define     SAT_CH0_INT_ENABLE_LNKSEQERR_MASK                            0x0020
#define     SAT_CH0_INT_ENABLE_LNKSEQERR_SHIFT                                5
#define     SAT_CH0_INT_ENABLE_TRNSPTSEQERR_MASK                         0x0040
#define     SAT_CH0_INT_ENABLE_TRNSPTSEQERR_SHIFT                             6
#define     SAT_CH0_INT_ENABLE_UNRECFISRCVD_MASK                         0x0080
#define     SAT_CH0_INT_ENABLE_UNRECFISRCVD_SHIFT                             7
#define     SAT_CH0_INT_ENABLE_PMODECHANGE_MASK                          0x0100
#define     SAT_CH0_INT_ENABLE_PMODECHANGE_SHIFT                              8
#define     SAT_CH0_INT_ENABLE_BISTRCVD_MASK                             0x0200
#define     SAT_CH0_INT_ENABLE_BISTRCVD_SHIFT                                 9
#define     SAT_CH0_INT_ENABLE_FPDMARCVD_MASK                            0x0400
#define     SAT_CH0_INT_ENABLE_FPDMARCVD_SHIFT                               10
#define     SAT_CH0_INT_ENABLE_FISTXRETRY_MASK                           0x0800
#define     SAT_CH0_INT_ENABLE_FISTXRETRY_SHIFT                              11

/* P0PMREG */
#define SAT_CH0_POWERMODE_REG                      (SAT_BASE_CH0_START + 0x118)
#define     SAT_CH0_POWERMODE_SLUMBERSTATUS_MASK                         0x0001
#define     SAT_CH0_POWERMODE_SLUMBERSTATUS_SHIFT                             0
#define         SAT_CH0_POWERMODE_SLUMBERSTATUS_CLEAR                    (1<<0)
#define     SAT_CH0_POWERMODE_PARTIALSTATUS_MASK                         0x0002
#define     SAT_CH0_POWERMODE_PARTIALSTATUS_SHIFT                             1
#define         SAT_CH0_POWERMODE_PARTIALSTATUS_CLEAR                    (1<<1)
#define     SAT_CH0_POWERMODE_SLUMBERREQ_MASK                            0x0004
#define     SAT_CH0_POWERMODE_SLUMBERREQ_SHIFT                                2
#define     SAT_CH0_POWERMODE_PARTIALREQ_MASK                            0x0008
#define     SAT_CH0_POWERMODE_PARTIALREQ_SHIFT                                3
#define     SAT_CH0_POWERMODE_WAKEUPREQ_MASK                             0x0010
#define     SAT_CH0_POWERMODE_WAKEUPREQ_SHIFT                                 4
#define     SAT_CH0_POWERMODE_CHANGESTATUS_MASK                          0x0020
#define     SAT_CH0_POWERMODE_CHANGESTATUS_SHIFT                              5
#define         SAT_CH0_POWERMODE_CHANGESTATUS_CLEAR                     (1<<5)

/* P0SISREG1 */
#define SAT_CH0_SCR0_SSTATUS_REG                   (SAT_BASE_CH0_START + 0x120)
#define     SAT_CH0_SCR0_SSTATUS_DET_MASK                                0x000F
#define     SAT_CH0_SCR0_SSTATUS_DET_SHIFT                                    0
#define         SAT_CH0_SCR0_SSTATUS_DET_NOTPRESENT                      (0<<0)
#define         SAT_CH0_SCR0_SSTATUS_DET_NOTESTABLISHED                  (0<<0)
#define         SAT_CH0_SCR0_SSTATUS_DET_DEVICENOPHY                     (1<<0)
#define         SAT_CH0_SCR0_SSTATUS_DET_DEVICEANDPHY                    (2<<0)
#define         SAT_CH0_SCR0_SSTATUS_DET_DEVICEANDPHY1                   (3<<0)
#define         SAT_CH0_SCR0_SSTATUS_DET_PHYOFFLINE                      (4<<0)
#define         SAT_CH0_SCR0_SSTATUS_DET_PHYINBISTLB                     (4<<0)
#define     SAT_CH0_SCR0_SSTATUS_SPD_MASK                                0x00F0
#define     SAT_CH0_SCR0_SSTATUS_SPD_SHIFT                                    4
#define         SAT_CH0_SCR0_SSTATUS_SPD_NOTPRESENT                      (0<<4)
#define         SAT_CH0_SCR0_SSTATUS_SPD_NOTESTABLISHED                  (0<<4)
#define         SAT_CH0_SCR0_SSTATUS_SPD_GEN1                            (1<<4)
#define         SAT_CH0_SCR0_SSTATUS_SPD_GEN2                            (2<<4)
#define     SAT_CH0_SCR0_SSTATUS_IPM_MASK                                0x0F00
#define     SAT_CH0_SCR0_SSTATUS_IPM_SHIFT                                    8
#define         SAT_CH0_SCR0_SSTATUS_IPM_NOTPRESENT                      (0<<8)
#define         SAT_CH0_SCR0_SSTATUS_IPM_NOTESTABLISHED                  (0<<8)
#define         SAT_CH0_SCR0_SSTATUS_IPM_ACTIVE                          (1<<8)
#define         SAT_CH0_SCR0_SSTATUS_IPM_PARTIALPM                       (2<<8)
#define         SAT_CH0_SCR0_SSTATUS_IPM_SLUMBERPM                       (4<<8)
#define         SAT_CH0_SCR0_SSTATUS_IPM_SLUMBERPM1                      (6<<8)

/* Note that the 32-bit SERROR Register is split */
/* into two separate 16-bit registers!           */

/* P0SIEREG1 */
#define SAT_CH0_SCR1_SERROR_ERR_REG                (SAT_BASE_CH0_START + 0x128)
#define     SAT_CH0_SCR1_SERROR_ERR_I_DINTREC_MASK                       0x0001
#define     SAT_CH0_SCR1_SERROR_ERR_I_DINTREC_SHIFT                           0
#define     SAT_CH0_SCR1_SERROR_ERR_M_COMMREC_MASK                       0x0002
#define     SAT_CH0_SCR1_SERROR_ERR_M_COMMREC_SHIFT                           1
#define     SAT_CH0_SCR1_SERROR_ERR_T_TRANSDINT_MASK                     0x0100
#define     SAT_CH0_SCR1_SERROR_ERR_T_TRANSDINT_SHIFT                         8
#define     SAT_CH0_SCR1_SERROR_ERR_C_PERSCOM_MASK                       0x0200
#define     SAT_CH0_SCR1_SERROR_ERR_C_PERSCOM_SHIFT                           9
#define     SAT_CH0_SCR1_SERROR_ERR_P_PROTOCOL_MASK                      0x0400
#define     SAT_CH0_SCR1_SERROR_ERR_P_PROTOCOL_SHIFT                         10
#define     SAT_CH0_SCR1_SERROR_ERR_E_INT_MASK                           0x0800
#define     SAT_CH0_SCR1_SERROR_ERR_E_INT_SHIFT                              11

/* P0SIEREG2 */
#define SAT_CH0_SCR1_SERROR_DIAG_REG               (SAT_BASE_CH0_START + 0x130)
#define     SAT_CH0_SCR1_SERROR_DIAG_N_PHYRDY_MASK                       0x0001
#define     SAT_CH0_SCR1_SERROR_DIAG_N_PHYRDY_SHIFT                           0
#define     SAT_CH0_SCR1_SERROR_DIAG_I_PHYINT_MASK                       0x0002
#define     SAT_CH0_SCR1_SERROR_DIAG_I_PHYINT_SHIFT                           1
#define     SAT_CH0_SCR1_SERROR_DIAG_W_COMMWAKE_MASK                     0x0004
#define     SAT_CH0_SCR1_SERROR_DIAG_W_COMMWAKE_SHIFT                         2
#define     SAT_CH0_SCR1_SERROR_DIAG_B_DECODE_MASK                       0x0008
#define     SAT_CH0_SCR1_SERROR_DIAG_B_DECODE_SHIFT                           3
#define     SAT_CH0_SCR1_SERROR_DIAG_D_DISPARITY_MASK                    0x0010
#define     SAT_CH0_SCR1_SERROR_DIAG_D_DISPARITY_SHIFT                        4
#define     SAT_CH0_SCR1_SERROR_DIAG_C_CRC_MASK                          0x0020
#define     SAT_CH0_SCR1_SERROR_DIAG_C_CRC_SHIFT                              5
#define     SAT_CH0_SCR1_SERROR_DIAG_H_HANDSHAKE_MASK                    0x0040
#define     SAT_CH0_SCR1_SERROR_DIAG_H_HANDSHAKE_SHIFT                        6
#define     SAT_CH0_SCR1_SERROR_DIAG_S_LINKSEQ_MASK                      0x0080
#define     SAT_CH0_SCR1_SERROR_DIAG_S_LINKSEQ_SHIFT                          7
#define     SAT_CH0_SCR1_SERROR_DIAG_T_TRNSPTSEQ_MASK                    0x0100
#define     SAT_CH0_SCR1_SERROR_DIAG_T_TRNSPTSEQ_SHIFT                        8
#define     SAT_CH0_SCR1_SERROR_DIAG_F_UNRECFIS_MASK                     0x0200
#define     SAT_CH0_SCR1_SERROR_DIAG_F_UNRECFIS_SHIFT                         9

/* P0SICREG1 */
#define SAT_CH0_SCR2_SCONTROL_REG                  (SAT_BASE_CH0_START + 0x138)
#define     SAT_CH0_SCR2_SCONTROL_DET_MASK                               0x000F
#define     SAT_CH0_SCR2_SCONTROL_DET_SHIFT                                   0
#define         SAT_CH0_SCR2_SCONTROL_DET_NODETECT                       (0<<0)
#define         SAT_CH0_SCR2_SCONTROL_DET_REINIT                         (1<<0)
#define         SAT_CH0_SCR2_SCONTROL_DET_RESET                          (1<<0)
#define         SAT_CH0_SCR2_SCONTROL_DET_DISABLE                        (4<<0)
#define     SAT_CH0_SCR2_SCONTROL_SPD_MASK                               0x00F0
#define     SAT_CH0_SCR2_SCONTROL_SPD_SHIFT                                   4
#define         SAT_CH0_SCR2_SCONTROL_SPD_NORESTRICT                     (0<<4)
#define         SAT_CH0_SCR2_SCONTROL_SPD_RESTRICT_GEN1                  (1<<4)
#define     SAT_CH0_SCR2_SCONTROL_IPM_MASK                               0x0F00
#define     SAT_CH0_SCR2_SCONTROL_IPM_SHIFT                                   8
#define         SAT_CH0_SCR2_SCONTROL_IPM_NORESTRICT                     (0<<8)
#define         SAT_CH0_SCR2_SCONTROL_IPM_NOPARTIAL                      (1<<8)
#define         SAT_CH0_SCR2_SCONTROL_IPM_NOSLUMBER                      (2<<8)
#define         SAT_CH0_SCR2_SCONTROL_IPM_NOPARTIALSLUMBER               (4<<8)
#define         SAT_CH0_SCR2_SCONTROL_IPM_NOPARTIALSLUMBER1              (3<<8)

/* SATA Reserved Registers 3 through 15 here */
#define SAT_CH0_SCR3_RESERVED_REG                  (SAT_BASE_CH0_START + 0x140)
#define SAT_CH0_SCR4_RESERVED_REG                  (SAT_BASE_CH0_START + 0x148)
#define SAT_CH0_SCR5_RESERVED_REG                  (SAT_BASE_CH0_START + 0x150)
#define SAT_CH0_SCR6_RESERVED_REG                  (SAT_BASE_CH0_START + 0x158)
#define SAT_CH0_SCR7_RESERVED_REG                  (SAT_BASE_CH0_START + 0x160)
#define SAT_CH0_SCR8_RESERVED_REG                  (SAT_BASE_CH0_START + 0x168)
#define SAT_CH0_SCR9_RESERVED_REG                  (SAT_BASE_CH0_START + 0x170)
#define SAT_CH0_SCR10_RESERVED_REG                 (SAT_BASE_CH0_START + 0x178)
#define SAT_CH0_SCR11_RESERVED_REG                 (SAT_BASE_CH0_START + 0x180)
#define SAT_CH0_SCR12_RESERVED_REG                 (SAT_BASE_CH0_START + 0x188)
#define SAT_CH0_SCR13_RESERVED_REG                 (SAT_BASE_CH0_START + 0x190)
#define SAT_CH0_SCR14_RESERVED_REG                 (SAT_BASE_CH0_START + 0x198)
#define SAT_CH0_SCR15_RESERVED_REG                 (SAT_BASE_CH0_START + 0x1A0)

#define SAT_CH0_EXT_IENB_REG                       (SAT_BASE_CH0_START + 0x1A8)
#define SAT_CH0_EXT_STS_REG                        (SAT_BASE_CH0_START + 0x1A8)
#define    SAT_CH0_EXT_STS_FPDMA_TSFREND_MASK                            0x0002
#define    SAT_CH0_EXT_STS_FPDMA_TSFREND_SHIFT                                1
#define       SAT_CH0_EXT_STS_FPDMA_TSFREND_CLEAR                        (1<<1)
#define       SAT_CH0_EXT_STS_FPDMA_TSFREND_END                          (1<<1)
#define       SAT_CH0_EXT_STS_FPDMA_TSFREND_ACTIVE                       (0<<1)
#define    SAT_CH0_EXT_STS_DRIVE_MASK                                    0x0001
#define    SAT_CH0_EXT_STS_DRIVE_SHIFT                                        0


#define SAT_VSP_BASE                               (ASX1_BASE + 0xEC000)
#define    SAT_VSP_00_REG                          (SAT_VSP_BASE + 0x00)
#define       SAT_VSP_00_60MHZ_INIT                                    0x020000
#define       SAT_VSP_00_74MHZ_INIT                                    0x020000
#define       SAT_VSP_00_CLK_DTCT_OVR_ENA_MASK                         0x080000
#define       SAT_VSP_00_CLK_DTCT_OVR_ENA_SHIFT                              19
#define       SAT_VSP_00_CLK_DTCT_OVR_ENA_DISABLED                      (0<<19)
#define       SAT_VSP_00_CLK_DTCT_OVR_ENA_ENABLED                       (1<<19)
#define       SAT_VSP_00_CLK_DTCT_OVR_MASK                             0x040000
#define       SAT_VSP_00_CLK_DTCT_OVR_SHIFT                                  18
#define       SAT_VSP_00_CLK_DTCT_OVR_FORCE_74                          (0<<18)
#define       SAT_VSP_00_CLK_DTCT_OVR_FORCE_60                          (1<<18)
#define    SAT_VSP_01_REG                          (SAT_VSP_BASE + 0x04)
#define       SAT_VSP_01_60MHZ_INIT                                    0x000800
#define       SAT_VSP_01_74MHZ_INIT                                    0x000800
#define    SAT_VSP_02_REG                          (SAT_VSP_BASE + 0x08)
#define       SAT_VSP_02_60MHZ_INIT                                    0x001FFF
#define       SAT_VSP_02_74MHZ_INIT                                    0x002772
#define    SAT_VSP_03_REG                          (SAT_VSP_BASE + 0x0C)
#define       SAT_VSP_03_60MHZ_INIT                                    0x6ACD93
#define       SAT_VSP_03_74MHZ_INIT                                    0x6DD097
#define    SAT_VSP_04_REG                          (SAT_VSP_BASE + 0x10)
#define       SAT_VSP_04_60MHZ_INIT                                    0x6B4889
#define       SAT_VSP_04_74MHZ_INIT                                    0x6DCA8B
#define    SAT_VSP_05_REG                          (SAT_VSP_BASE + 0x14)
#define       SAT_VSP_05_60MHZ_INIT                                    0x1A0C00
#define       SAT_VSP_05_74MHZ_INIT                                    0x1A0C00
#define    SAT_VSP_06_REG                          (SAT_VSP_BASE + 0x18)
#define       SAT_VSP_06_60MHZ_INIT                                    0x114AFD
#define       SAT_VSP_06_74MHZ_INIT                                    0x114AFD
#define    SAT_VSP_07_REG                          (SAT_VSP_BASE + 0x1C)
#define       SAT_VSP_07_60MHZ_INIT                                    0x003D58
#define       SAT_VSP_07_74MHZ_INIT                                    0x002738
#define    SAT_VSP_08_REG                          (SAT_VSP_BASE + 0x20)
#define       SAT_VSP_08_60MHZ_INIT                                    0x000000
#define       SAT_VSP_08_74MHZ_INIT                                    0x000000
#define    SAT_VSP_09_REG                          (SAT_VSP_BASE + 0x24)
#define       SAT_VSP_09_60MHZ_INIT                                    0xC55C00
#define       SAT_VSP_09_74MHZ_INIT                                    0xC55C00
#define    SAT_VSP_10_REG                          (SAT_VSP_BASE + 0x28)
#define       SAT_VSP_10_60MHZ_INIT                                    0x030251
#define       SAT_VSP_10_74MHZ_INIT                                    0x000250
#define    SAT_VSP_11_REG                          (SAT_VSP_BASE + 0x2C)
#define       SAT_VSP_11_60MHZ_INIT                                    0xBBF000
#define       SAT_VSP_11_74MHZ_INIT                                    0xB97000
#define    SAT_VSP_12_REG                          (SAT_VSP_BASE + 0x30)
#define       SAT_VSP_12_60MHZ_INIT                                    0x000471
#define       SAT_VSP_12_74MHZ_INIT                                    0x000434
#define    SAT_VSP_13_REG                          (SAT_VSP_BASE + 0x34)
#define       SAT_VSP_13_60MHZ_INIT                                    0x000000
#define       SAT_VSP_13_74MHZ_INIT                                    0x000000
#define    SAT_VSP_14_REG                          (SAT_VSP_BASE + 0x38)
#define       SAT_VSP_14_60MHZ_INIT                                    0x000001
#define       SAT_VSP_14_74MHZ_INIT                                    0x000001
#define    SAT_VSP_15_REG                          (SAT_VSP_BASE + 0x3C)
#define       SAT_VSP_15_RX_LOCKED_MASK                                0x000010
#define       SAT_VSP_15_RX_LOCKED_SHIFT                                      4
#define       SAT_VSP_15_RX_LOCKED                                       (1<<4)
#define       SAT_VSP_15_CLOCK_DETECT_MASK                             0x000040
#define       SAT_VSP_15_CLOCK_DETECT_SHIFT                                   6
#define       SAT_VSP_15_CLOCK_DETECT_60MHZ                              (1<<6)
#define       SAT_VSP_15_CLOCK_DETECT_75MHZ                              (0<<6)

#define    SAT_VSP_16_REG                          (SAT_VSP_BASE + 0x40)
#define    SAT_VSP_17_REG                          (SAT_VSP_BASE + 0x44)
#define    SAT_VSP_18_REG                          (SAT_VSP_BASE + 0x48)
#define    SAT_VSP_19_REG                          (SAT_VSP_BASE + 0x4C)

/**********/
/* CRYPTO */
/**********/

#define CRY_BASE                          (HSX_BASE + 0x30000)
#define CRY_CHAN_BANK_SIZE                (0x100)
#define CRY_CHAN_MAP_BASE                 (CRY_BASE + 0x14)
#define CRY_CHAN_REG_BASE                 (CRY_BASE + 0x100)
#define CRY_CHAN_CTRL_REG_OFFSET          (0x00)
#define CRY_CHAN_STAT_REG_OFFSET          (0x04)
#define CRY_CHAN_BYTE_COUNT_OFFSET        (0x08)
#define CRY_CHAN_BUF_STAT_OFFSET        (0x0C)
#define CRY_CHAN_SRC_ADDR_REG_OFFSET           (0x10)
#define CRY_CHAN_DEST_ADDR_REG_OFFSET          (0x14)
#define CRY_CHAN_MODE_REG_OFFSET          (0x18)

/* General Crypto registers and definitions */
#define CRY_CAPABILITY_REG                (CRY_BASE + 0x00)
    #define CRY_CAP_AES_MASK                  (0x00100000)
    #define CRY_CAP_AES_SHIFT                 (20)
    #define CRY_CAP_TDES2_MASK                (0x00080000)
    #define CRY_CAP_TDES2_SHIFT               (19)
    #define CRY_CAP_TDES3_MASK                (0x00040000)
    #define CRY_CAP_TDES3_SHIFT               (18)
    #define CRY_CAP_DES_MASK                  (0x00020000)                      
    #define CRY_CAP_DES_SHIFT                 (17)
#define CRY_GENERAL_INT_REG               (CRY_BASE + 0x04)
    #define CRY_GEN_INT_KEY1_PARITY_ERR_MASK  (0x00000002)
    #define CRY_GEN_INT_KEY1_PARITY_ERR_SHIFT (1)
    #define CRY_GEN_INT_KEY0_PARITY_ERR_MASK  (0x00000001)
    #define CRY_GEN_INT_KEY0_PARITY_ERR_SHIFT (0)
#define CRY_INT_ENABLE_REG                (CRY_BASE + 0x08)
    #define CRY_INT_CH3_INT_MASK              (0x00000008)
    #define CRY_INT_CH3_INT_SHIFT             (3)
        #define CRY_INT_ENABLE                (0x1)
        #define CRY_INT_DISABLE               (0x0)
    #define CRY_INT_CH2_INT_MASK              (0x00000004)
    #define CRY_INT_CH2_INT_SHIFT             (2)
        /* Enable/Disable same as above */
    #define CRY_INT_CH1_INT_MASK              (0x00000002)
    #define CRY_INT_CH1_INT_SHIFT             (1)
        /* Enable/Disable same as above */
    #define CRY_INT_GEN_INT_MASK              (0x00000001)
    #define CRY_INT_GEN_INT_SHIFT             (0)
        /* Enable/Disable same as above */
#define CRY_INT_STATUS_REG                (CRY_BASE + 0x0C)
    /* Same bit definitions as the Enable register */
#define CRY_CHANNEL_ACCESS_REQUEST_REG    (CRY_BASE + 0x20)
    #define CRY_CHAN_ACCESS_REQ_SSP_SP_MASK   (0x00002000)
    #define CRY_CHAN_ACCESS_REQ_SSP_SP_SHIFT  (13)
    #define CRY_CHAN_ACCESS_REQ_HOST_SP_MASK  (0x00001000)
    #define CRY_CHAN_ACCESS_REQ_HOST_SP_SHIFT (12)
    #define CRY_CHAN_ACCESS_REQ_SSP_CH3_MASK  (0x00000200)
    #define CRY_CHAN_ACCESS_REQ_SSP_CH3_SHIFT (9) 
    #define CRY_CHAN_ACCESS_REQ_HOST_CH3_MASK (0x00000100)
    #define CRY_CHAN_ACCESS_REQ_HOST_CH3_SHIFT (8) 
    #define CRY_CHAN_ACCESS_REQ_SSP_CH2_MASK  (0x00000020)
    #define CRY_CHAN_ACCESS_REQ_SSP_CH2_SHIFT (5) 
    #define CRY_CHAN_ACCESS_REQ_HOST_CH2_MASK (0x00000010) 
    #define CRY_CHAN_ACCESS_REQ_HOST_CH2_SHIFT (4) 
    #define CRY_CHAN_ACCESS_REQ_SSP_CH1_MASK  (0x00000002)
    #define CRY_CHAN_ACCESS_REQ_SSP_CH1_SHIFT (1)
    #define CRY_CHAN_ACCESS_REQ_HOST_CH1_MASK (0x00000001)
    #define CRY_CHAN_ACCESS_REQ_HOST_CH1_SHIFT (0) 
#define CRY_KEY_VAULT_VALIDITY_0_REG      (CRY_BASE + 0x30)
#define CRY_KEY_VAULT_VALIDITY_1_REG      (CRY_BASE + 0x34)
#define CRY_KEY_VAULT_BASE_ADDR           (CRY_BASE + 0x1000)
#define CRY_KEY_VAULT_KEY_ADDR(index) (CRY_KEY_VAULT_BASE_ADDR + (index*8))

/* Channel control registers */
#define CRY_CHAN_CTRL_REG(ch)      (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_CHAN_CTRL_REG_OFFSET)
#define CRY_CHAN_STAT_REG(ch)      (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_CHAN_STAT_REG_OFFSET)
#define CRY_CHAN_SRC_ADDR_REG(ch)  (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_CHAN_SRC_ADDR_REG_OFFSET)
#define CRY_CHAN_DEST_ADDR_REG(ch) (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_CHAN_DEST_ADDR_REG_OFFSET)
#define CRY_CHAN_MODE_REG(ch)      (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_CHAN_MODE_REG_OFFSET)

/* Channel 1 (Key channel) */

/* CRY_CHAN_CTRL_REG bit defs */
    #define CRY_KEY_CHAN_CTRL_KEY_SEL_MASK    (0x00FF0000)
    #define CRY_KEY_CHAN_CTRL_KEY_SEL_SHIFT   (16)
        #define CRY_KEY_CHAN_CTRL_KEY_SEL_OTP2    (0x02)
        #define CRY_KEY_CHAN_CTRL_KEY_SEL_OTP1    (0x01)
        #define CRY_KEY_CHAN_CTRL_KEY_SEL_OTP1_HDCP (0x00)
    #define CRY_KEY_CHAN_CTRL_KEY_TYPE_MASK    (0x00008000)
    #define CRY_KEY_CHAN_CTRL_KEY_TYPE_SHIFT   (15)
        #define CRY_KEY_CHAN_CTRL_KEY_TYPE_NON_VOLATILE (1)
        #define CRY_KEY_CHAN_CTRL_KEY_TYPE_VOLATILE (0)
    #define CRY_KEY_CHAN_CTRL_KEY_MOD_MASK    (0x00004000)
    #define CRY_KEY_CHAN_CTRL_KEY_MOD_SHIFT   (14)
        #define CRY_KEY_CHAN_CTRL_KEY_MOD_ENABLE  (1)
        #define CRY_KEY_CHAN_CTRL_KEY_MOD_DISABLE (0)
    #define CRY_KEY_CHAN_CTRL_SRC_SEL_MASK    (0x00000400)
    #define CRY_KEY_CHAN_CTRL_SRC_SEL_SHIFT   (10)
        #define CRY_KEY_CHAN_CTRL_SRC_SEL_REGS  (1)
        #define CRY_KEY_CHAN_CTRL_SRC_SEL_KEY_VAULT (0)
    #define CRY_KEY_CHAN_CTRL_DEST_SEL_MASK    (0x00000300)
    #define CRY_KEY_CHAN_CTRL_DEST_SEL_SHIFT   (8)
        #define CRY_KEY_CHAN_CTRL_DEST_SEL_PROTOKEY  (0x3)
        #define CRY_KEY_CHAN_CTRL_DEST_SEL_SSI_BUS   (0x2)
        #define CRY_KEY_CHAN_CTRL_DEST_SEL_KEY_RAM   (0x1)
        #define CRY_KEY_CHAN_CTRL_DEST_SEL_SYS_ADDR  (0x0)
    #define CRY_KEY_CHAN_CTRL_MODE_MASK    (0x000000f0)
    #define CRY_KEY_CHAN_CTRL_MODE_SHIFT   (4)
        #define CRY_KEY_CHAN_CTRL_MODE_AES   (0x4)
        #define CRY_KEY_CHAN_CTRL_MODE_TDES2 (0x3)
        #define CRY_KEY_CHAN_CTRL_MODE_TDES3 (0x2)
    #define CRY_KEY_CHAN_CTRL_INT_ENABLE_MASK    (0x00000008)
    #define CRY_KEY_CHAN_CTRL_INT_ENABLE_SHIFT   (3)
        #define CRY_KEY_CHAN_INT_ENABLE   (0x1)
        #define CRY_KEY_CHAN_INT_DISABLE  (0x0)
    #define CRY_KEY_CHAN_ENABLE_MASK    (0x00000001)
    #define CRY_KEY_CHAN_ENABLE_SHIFT   (0)
        #define CRY_KEY_CHAN_ENABLE   (0x1)
        #define CRY_KEY_CHAN_DISABLE  (0x0)
/* CRY_CHAN_STAT_REG bit defs */
    #define CRY_KEY_CHAN_STAT_CH_TYPE_MASK    (0xF0000000)
    #define CRY_KEY_CHAN_STAT_CH_TYPE_SHIFT   (28)
        #define CRY_KEY_CHAN_STAT_TYPE_KEY_CHAN (0x0)
    #define CRY_KEY_CHAN_STAT_INVALID_OP_MASK    (0x00000008)
    #define CRY_KEY_CHAN_STAT_INVALID_OP_SHIFT   (3)
    #define CRY_KEY_CHAN_STAT_DEST_ERROR_MASK    (0x00000004)
    #define CRY_KEY_CHAN_STAT_DEST_ERROR_SHIFT   (2)
    #define CRY_KEY_CHAN_STAT_INT_STATUS_MASK    (0x00000001)
    #define CRY_KEY_CHAN_STAT_INT_STATUS_SHIFT   (0)
/* CRY_CHAN_SRC_ADDR_REG (Key Vault Source) bit defs */
    #define CRY_KEY_CHAN_SRC_KEY_VAULT_INDEX_MASK    (0x000000FF)
    #define CRY_KEY_CHAN_SRC_KEY_VAULT_INDEX_SHIFT   (0)
/* CRY_CHAN_DEST_ADDR_REG (for DEST==Key Gen Logic) */
    #define CRY_KEY_CHAN_KEY_DEST_EVEN_ODD_MASK    (0x00000010)
    #define CRY_KEY_CHAN_KEY_DEST_EVEN_ODD_SHIFT   (4)
    #define CRY_KEY_CHAN_KEY_DEST_INDEX_MASK    (0x00000003)
    #define CRY_KEY_CHAN_KEY_DEST_INDEX_SHIFT   (0)
/* CRY_CHAN_MODE_REG */
    #define CRY_KEY_CHAN_KEY_MODE_MASK    (0x00000400)
    #define CRY_KEY_CHAN_KEY_MODE_SHIFT   (10)
        #define CRY_KEY_CHAN_MODE_BIG_ENDIAN   (0x1)
        #define CRY_KEY_CHAN_MODE_LITTLE_ENDIAN  (0x0)
    #define CRY_KEY_CHAN_OUTPUT_MODE_MASK    (0x00000200)
    #define CRY_KEY_CHAN_OUTPUT_MODE_SHIFT   (9)
        /* Big/Little Endian same as above */
    #define CRY_KEY_CHAN_INPUT_MODE_MASK    (0x00000100)
    #define CRY_KEY_CHAN_INPUT_MODE_SHIFT   (8)
        /* Big/Little Endian same as above */
#define CRY_KEY_CHAN_SRC_REG_BASE           (CRY_BASE + 0x120)

/* Channel 2 and 3 (bulk data channels) */

#define CRY_CHAN_MAP_REG(ch)             (CRY_BASE + 0x14 + ((ch-2)*4))
    #define CRY_CHAN_MAP_BASE_ADDR_MASK       (0xFFFF0000)
    #define CRY_CHAN_MAP_BASE_ADDR_SHIFT      (16)
    #define CRY_CHAN_MAP_RANGE_SIZE_MASK      (0x0000FFFF)
    #define CRY_CHAN_MAP_RANGE_SIZE_SHIFT     (0)
        #define CRY_CHAN_MAP_RANGE_64_KB          (0xFFFF)
        #define CRY_CHAN_MAP_RANGE_128_KB         (0xFFFE)
        #define CRY_CHAN_MAP_RANGE_256_KB         (0xFFFC)
        #define CRY_CHAN_MAP_RANGE_512_KB         (0xFFF8)
        #define CRY_CHAN_MAP_RANGE_1_MB           (0xFFF0)
        #define CRY_CHAN_MAP_RANGE_2_MB           (0xFFE0)
        #define CRY_CHAN_MAP_RANGE_4_MB           (0xFFC0)
        #define CRY_CHAN_MAP_RANGE_8_MB           (0xFF80)
        #define CRY_CHAN_MAP_RANGE_16_MB          (0xFF00)
        #define CRY_CHAN_MAP_RANGE_32_MB          (0xFE00)
        #define CRY_CHAN_MAP_RANGE_64_MB          (0xFC00)
        #define CRY_CHAN_MAP_RANGE_128_MB         (0xF800)
        #define CRY_CHAN_MAP_RANGE_256_MB         (0xF000)
/* CRY_CHAN_CTRL_REG bit defs */
    #define CRY_BULK_CHAN_CTRL_KEY_SEL_MASK    (0x00FF0000)
    #define CRY_BULK_CHAN_CTRL_KEY_SEL_SHIFT   (16)
        #define CRY_BULK_CHAN_CTRL_KEY_SEL_HW_GEN    (0x03)
        #define CRY_BULK_CHAN_CTRL_KEY_SEL_OTP2    (0x02)
        #define CRY_BULK_CHAN_CTRL_KEY_SEL_OTP1    (0x01)
        #define CRY_BULK_CHAN_CTRL_KEY_SEL_OTP1_HDCP (0x00)
    #define CRY_BULK_CHAN_CTRL_KEY_TYPE_MASK    (0x00008000)
    #define CRY_BULK_CHAN_CTRL_KEY_TYPE_SHIFT   (15)
        #define CRY_BULK_CHAN_CTRL_KEY_TYPE_NON_VOLATILE (1)
        #define CRY_BULK_CHAN_CTRL_KEY_TYPE_VOLATILE (0)
    #define CRY_BULK_CHAN_CTRL_KEY_MOD_MASK    (0x00004000)
    #define CRY_BULK_CHAN_CTRL_KEY_MOD_SHIFT   (14)
        #define CRY_BULK_CHAN_CTRL_KEY_MOD_ENABLE  (1)
        #define CRY_BULK_CHAN_CTRL_KEY_MOD_DISABLE (0)
    #define CRY_BULK_CHAN_CTRL_PID_MODE_MASK    (0x00003000)
    #define CRY_BULK_CHAN_CTRL_PID_MODE_SHIFT   (12)
        #define CRY_BULK_CHAN_CTRL_PID_MODE_PID_HDD  (0x2)
        #define CRY_BULK_CHAN_CTRL_PID_MODE_PID_TS  (0x1)
        #define CRY_BULK_CHAN_CTRL_PID_MODE_NORMAL  (0x0)
    #define CRY_BULK_CHAN_CTRL_PID_ODD_EVEN_MASK    (0x00000800)
    #define CRY_BULK_CHAN_CTRL_PID_ODD_EVEN_SHIFT   (11)
        #define CRY_BULK_CHAN_CTRL_PID_ODD  (1)
        #define CRY_BULK_CHAN_CTRL_PID_EVEN (0)
    #define CRY_BULK_CHAN_CTRL_64BIT_MASK    (0x00000400)
    #define CRY_BULK_CHAN_CTRL_64BIT_SHIFT   (10)
        #define CRY_BULK_CHAN_CTRL_64BIT_DISABLE  (1)
        #define CRY_BULK_CHAN_CTRL_64BIT_ENABLE (0)
    #define CRY_BULK_CHAN_CTRL_DEST_MASTER_MASK    (0x00000200)
    #define CRY_BULK_CHAN_CTRL_DEST_MASTER_SHIFT   (9)
        #define CRY_BULK_CHAN_CTRL_MASTER  (1)
        #define CRY_BULK_CHAN_CTRL_SLAVE (0)
    #define CRY_BULK_CHAN_CTRL_SRC_MASTER_MASK    (0x00000100)
    #define CRY_BULK_CHAN_CTRL_SRC_MASTER_SHIFT   (8)
        /* Master/Slave same as above */
    #define CRY_BULK_CHAN_CTRL_MODE_MASK    (0x000000f0)
    #define CRY_BULK_CHAN_CTRL_MODE_SHIFT   (4)
        #define CRY_BULK_CHAN_CTRL_MODE_AES   (0x4)
        #define CRY_BULK_CHAN_CTRL_MODE_TDES2 (0x3)
        #define CRY_BULK_CHAN_CTRL_MODE_TDES3 (0x2)
        #define CRY_BULK_CHAN_CTRL_MODE_DES   (0x1)
    #define CRY_BULK_CHAN_CTRL_INT_ENABLE_MASK    (0x00000008)
    #define CRY_BULK_CHAN_CTRL_INT_ENABLE_SHIFT   (3)
        #define CRY_BULK_CHAN_INT_ENABLE   (0x1)
        #define CRY_BULK_CHAN_INT_DISABLE  (0x0)
    #define CRY_BULK_CHAN_CTRL_OP_MASK    (0x00000002)
    #define CRY_BULK_CHAN_CTRL_OP_SHIFT   (1)
        #define CRY_BULK_CHAN_CTRL_OP_ENCRYPT  (1)
        #define CRY_BULK_CHAN_CTRL_OP_DECRYPT (0)
    #define CRY_BULK_CHAN_ENABLE_MASK    (0x00000001)
    #define CRY_BULK_CHAN_ENABLE_SHIFT   (0)
        #define CRY_BULK_CHAN_ENABLE   (0x1)
        #define CRY_BULK_CHAN_DISABLE  (0x0)
/* CRY_CHAN_STAT_REG bit defs */
    #define CRY_BULK_CHAN_STAT_CH_TYPE_MASK    (0xF0000000)
    #define CRY_BULK_CHAN_STAT_CH_TYPE_SHIFT   (28)
        #define CRY_BULK_CHAN_STAT_TYPE_BULK_CHAN (0x1)
    #define CRY_BULK_CHAN_STAT_DEST_ERROR_MASK    (0x00000004)
    #define CRY_BULK_CHAN_STAT_DEST_ERROR_SHIFT   (2)
    #define CRY_BULK_CHAN_STAT_SRC_ERROR_MASK    (0x00000002)
    #define CRY_BULK_CHAN_STAT_SRC_ERROR_SHIFT   (1)
    #define CRY_BULK_CHAN_STAT_INT_STATUS_MASK    (0x00000001)
    #define CRY_BULK_CHAN_STAT_INT_STATUS_SHIFT   (0)
#define CRY_BULK_CHAN_BYTE_COUNT_REG(ch)             (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_CHAN_BYTE_COUNT_OFFSET)
#define CRY_BULK_CHAN_BUF_STAT_REG(ch)             (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_CHAN_BUF_STAT_OFFSET)
    #define CRY_BULK_CHAN_DEST_COUNT_MASK  (0x0000FF00)
    #define CRY_BULK_CHAN_DEST_COUNT_SHIFT (8)
    #define CRY_BULK_CHAN_SRC_COUNT_MASK  (0x000000FF)
    #define CRY_BULK_CHAN_SRC_COUNT_SHIFT (0)
/* CRY_CHAN_MODE_REG */
    #define CRY_BULK_CHAN_BURST_SIZE_MASK    (0x0000C000)
    #define CRY_BULK_CHAN_BURST_SIZE_SHIFT   (14)
        #define CRY_BULK_CHAN_BURST_32WORDS      (0x2)
        #define CRY_BULK_CHAN_BURST_16WORDS      (0x1)
        #define CRY_BULK_CHAN_BURST_8WORDS      (0x0)
    #define CRY_BULK_CHAN_FIFO_REW_MASK      (0x00001000)
    #define CRY_BULK_CHAN_FIFO_REW_SHIFT     (12)
        #define CRY_BULK_CHAN_FIFO_REW_ENABLE (0x1)
        #define CRY_BULK_CHAN_FIFO_REW_DISABLE (0x0)
    #define CRY_BULK_CHAN_KEY_MODE_MASK    (0x00000400)
    #define CRY_BULK_CHAN_KEY_MODE_SHIFT   (10)
        #define CRY_BULK_CHAN_MODE_BIG_ENDIAN   (0x1)
        #define CRY_BULK_CHAN_MODE_LITTLE_ENDIAN  (0x0)
    #define CRY_BULK_CHAN_OUTPUT_MODE_MASK    (0x00000200)
    #define CRY_BULK_CHAN_OUTPUT_MODE_SHIFT   (9)
        /* Big/Little Endian same as above */
    #define CRY_BULK_CHAN_INPUT_MODE_MASK    (0x00000100)
    #define CRY_BULK_CHAN_INPUT_MODE_SHIFT   (8)
        /* Big/Little Endian same as above */
#define CRY_BULK_CHAN_PID_INDEX_OFFSET       (0x40)
#define CRY_BULK_CHAN_PID_INDEX_BASE(ch)         (CRY_CHAN_REG_BASE + ((ch-1) * CRY_CHAN_BANK_SIZE) + CRY_BULK_CHAN_PID_INDEX_OFFSET)

/* Secure Packet Data Port */
#define CRY_SP_CHAN_REG_BASE_ADDR              (CRY_BASE + 0x190)

#endif   /* #ifdef _TRINITY_H_ */

/*******************************************************************************
 * Modifications:
 * $Log: 
 *  207  mpeg      1.206       11/11/2005 3:56:57 PM  Adrian Kwong    CR(s) 
 *        16577 : Added definitions for additional diagnostic registers 
 *        introduced in rev c for the SATA controller.
 *  206  mpeg      1.205       11/9/2005 10:26:34 AM  Tim White       CR(s) 
 *        16513 : Update PVC_DECODE_CMD definitions for Sub-GOP trickmode 
 *        implementation.
 *        
 *        
 *  205  mpeg      1.204       11/8/2005 10:45:29 AM  Regina Joiner   CR(s) 
 *        16494 16496 : Add the Audio Sync Limit register to improve A/V sync.
 *  204  mpeg      1.203       11/3/2005 3:24:37 PM   Regina Joiner   CR(s) 
 *        16405 16407 : Added register information for the audio stream status.
 *  203  mpeg      1.202       11/1/2005 1:33:41 PM   LinLin Gao      CR(s) 
 *        16416 : Modified AMP_STREAM_ERROR_REG offset from 0x10 to 0xe.
 *  202  mpeg      1.201       10/18/2005 6:46:40 PM  Billy Jackman   CR(s) 
 *        15447 16182 : Remove extraneous definition of 
 *        HOST_VID_INT_STATUS_REG. Define PCI_IO_TIMEOUT_REG.
 *  201  mpeg      1.200       10/14/2005 9:52:30 AM  Angela Swartz   CR(s) 
 *        16118 : added ENCTOP_DAC_ENABLE_DAC_ABCDEF/DEF_MASK
 *  200  mpeg      1.199       10/7/2005 5:30:48 PM   Angela Swartz   CR(s) 
 *        15998 : added new bits in HDMI revC
 *  199  mpeg      1.198       10/6/2005 3:38:55 PM   Angela Swartz   CR(s) 
 *        15998 : added macro ENC_TIM_GEN_BASE() for the encoder timer 
 *        generators. It is used to map to the correct address base for the 3 
 *        encoder timing generators
 *  198  mpeg      1.197       10/4/2005 12:21:50 PM  Regina Joiner   CR(s) 
 *        15916 15918 : Continuation of previous checkin.
 *  197  mpeg      1.196       10/4/2005 11:53:38 AM  Regina Joiner   CR(s) 
 *        15916 15918 : Added PTS Error and Video Decoder Speed registers.
 *  196  mpeg      1.195       10/3/2005 3:15:50 PM   Angela Swartz   CR(s) 
 *        15819 : added Rev C support
 *  195  mpeg      1.194       9/28/2005 6:04:27 PM   Tim White       CR(s) 
 *        15841 : Add Video CMD List support.
 *        
 *        
 *  194  mpeg      1.193       9/7/2005 4:00:16 PM    LinLin Gao      CR(s) 
 *        15570 : Corrected APP_PORT_FMT_CLK_SEL_MASK.
 *  193  mpeg      1.192       8/31/2005 5:07:52 AM   Ofer Senderovitz CR(s) 
 *        15475 : Add some DMA defines for the CM use and fix two DMA macros
 *  192  mpeg      1.191       8/25/2005 1:25:29 PM   Angela Swartz   CR(s) 
 *        15264 : added new registers in video stream descriptor. These 
 *        registers are used for bsp to program and synchronize the prescaler 
 *        and drm modules
 *  191  mpeg      1.190       8/24/2005 5:19:08 PM   Kunal Shah      CR(s) 
 *        15381 : Enable DMA race condition in Rev B part.
 *  190  mpeg      1.189       8/22/2005 10:58:14 AM  Chingling Wang  CR(s) 
 *        15332 : add macro for trinity Rev ID sequence
 *  189  mpeg      1.188       8/19/2005 3:16:44 PM   LinLin Gao      CR(s) 
 *        15320 : Corrected APP_STR_CTRL_CHAN_MAP_RL_RR and LL_LR definitions. 
 *        They were inadvertently modified during file checkin.
 *  188  mpeg      1.187       8/17/2005 11:56:10 AM  Kenneth Smeltzer CR(s) 
 *        15283 : Ensure the patch for a DMA race condition is only applied to 
 *        Rev A parts.
 *  187  mpeg      1.186       8/16/2005 2:11:38 PM   James Minor     CR(s) 
 *        15271 : Added macro to aid in putting keys into the key RAM for TSP 
 *        descrambling.
 *  186  mpeg      1.185       8/16/2005 10:39:00 AM  Billy Jackman   CR(s) 
 *        13005 : Include definitions of Image Port registers from avc.h.
 *  185  mpeg      1.184       8/15/2005 2:55:48 PM   Chingling Wang  CR(s) 
 *        15263 : Add new macro ISTRINITYB2
 *  184  mpeg      1.183       8/12/2005 5:09:06 PM   Tim White       CR(s) 
 *        15253 : Add PVC_DECODE_CMD_DESC structure and size.
 *        
 *        
 *  183  mpeg      1.182       8/12/2005 10:44:26 AM  Bobby Bradford  Change 
 *        the linux kernel conditional to look for __STBCFG_H__.  The STBCFG.H 
 *        file is NOT included in ANY linux kernel files, but is included in 
 *        normal Edwards driver files.  This should allow all of the builds to 
 *        function properly with a common trinity.h file.
 *  182  mpeg      1.181       8/9/2005 1:57:53 PM    Bobby Bradford  Add 
 *        linux-specific definitions (to be compiled in linux kernel only).  
 *        Add support for HS UART in the UART and INTERRUPT sections.
 *  181  mpeg      1.180       8/4/2005 1:16:13 PM    Angela Swartz   CR(s) 
 *        15162 : moved VIDEO_UCODE_UPDATES_DRM into revA block, so it is not 
 *        defined for RevB. for RevB, the workaround or fix is not needed.
 *  180  mpeg      1.179       7/27/2005 10:40:56 AM  Dave Aerne      CR(s) 
 *        15075 : corrected definition of app port lrck polarity defines.
 *  179  mpeg      1.178       7/27/2005 9:44:28 AM   Billy Jackman   CR(s) 
 *        14750 : Add specifications for the offset of registers in the video 
 *        stream table.
 *  178  mpeg      1.177       7/15/2005 5:14:13 PM   Angela Swartz   CR(s) 
 *        14877 : added macro ISTRINITYREVB1 and DRM bug flag 
 *        DRM_HAS_RANDOM_LINE_BUG, the bug flag will be true if running on REV 
 *        B0, will be false when running on RevB1 and beyond; 
 *        
 *        Modified some prescaler registers
 *  177  mpeg      1.176       7/8/2005 10:28:49 AM   Xin Golden      CR(s) 
 *        14931 : added a flag to indicate trinity revB has a smartcard 
 *        hardware bug.
 *  176  mpeg      1.175       7/7/2005 7:21:42 PM    Angela Swartz   CR(s) 
 *        14877 : Added #define HAS_POSTPROCESSOR as YES for trinity RevB and 
 *        beyond
 *  175  mpeg      1.174       7/6/2005 7:53:47 PM    Adrian Kwong    CR(s) 
 *        14915 14654 : Added SATA VSP bit definitions for clock detection 
 *        override.  This addresses stability on certain boards where 
 *        interference causes the SATA PHY to mis-detect the presence of a 
 *        60MHz crystal, thus confusing the driver from thinking a drive is 
 *        present.
 *  174  mpeg      1.173       7/1/2005 7:15:27 PM    James Minor     CR(s) 
 *        14878 : Added register definitions for Crypto module.
 *  173  mpeg      1.172       6/30/2005 11:31:08 AM  Dave Wilson     CR(s) 
 *        14840 : Added definitions related to the 3rd IIC interface on Trinity
 *         rev B.
 *  172  mpeg      1.171       6/29/2005 3:57:38 PM   Billy Jackman   CR(s) 
 *        14839 : Add register definitions for skip and repeat fields in the 
 *        skip/repeat count register.
 *  171  mpeg      1.170       6/24/2005 8:54:09 AM   Bobby Bradford  CR(s) 
 *        14789 : Restore revision changes that were lost in previous check-in.
 *  170  mpeg      1.169       6/23/2005 6:35:48 PM   Miles Bintz     CR(s) 
 *        14789 : added support for new features of ISA bus controller
 *  169  mpeg      1.168       6/23/2005 6:07:42 PM   LinLin Gao      CR(s) 
 *        14783 : Corrected APP_PORT_CHAN_STAT_SAMP_FREQ definitions.
 *  168  mpeg      1.167       6/23/2005 5:26:58 PM   Xin Golden      CR(s) 
 *        14708 : modified smartcard TCTRL register to define bit for hardware 
 *        flow control support.
 *  167  mpeg      1.166       6/21/2005 10:35:47 PM  Regina Joiner   CR(s) 
 *        14757 : Modified the AMP_STREAM_CTRL_SYNC_ONLY to read as 
 *        AMP_STREAM_CTRL_SKIP.  This will also the audio decoder to skip 
 *        decoding.  This is useful during STC trickmodes.
 *  166  mpeg      1.165       6/21/2005 9:11:45 PM   Billy Jackman   CR(s) 
 *        14755 : Add support for a triple buffer control bit in the video 
 *        codec control register.
 *  165  mpeg      1.164       6/13/2005 7:38:21 PM   Billy Jackman   CR(s) 
 *        14655 : Added register definitions for Deinterlacer.
 *        
 *        Corrected definition of VID_STREAM_DEINT_MCI_PARM_BUFF_ADDR_REG.
 *  164  mpeg      1.163       6/13/2005 5:56:00 PM   Kenneth Smeltzer CR(s) 
 *        14586 : Added IRQ definitions for new playback event types.
 *  163  mpeg      1.162       6/9/2005 9:14:19 AM    LinLin Gao      CR(s) 
 *        14576 : Corrected MISC_ALPHA_BL3_VALUE_FIRST and 
 *        MICS_ALPHA_BL3_VALUE_SECOND definititions.
 *  162  mpeg      1.161       6/6/2005 5:55:39 PM    Angela Swartz   CR(s) 
 *        14516 : added the definitions for the new register 
 *        HDMI_TGEN_CONFIG_REG for RevB
 *  161  mpeg      1.160       5/31/2005 6:32:04 PM   Adrian Kwong    CR(s) 
 *        14463 : Added Serial ATA references for rev B support.
 *  160  mpeg      1.159       5/25/2005 3:34:15 PM   Tim White       CR(s) 
 *        14394 : Add video cmd list support microcode definitions.
 *        
 *        
 *  159  mpeg      1.158       5/25/2005 1:10:19 PM   Angela Swartz   CR(s) 
 *        14356 : corrected the register addresses of DRM_VS_COEFF_MEM_ADDRESS 
 *        and DRM_VS_COEFF_MEM_CTRL registers new in RevB
 *  158  mpeg      1.157       5/24/2005 3:14:16 PM   Angela Swartz   CR(s) 
 *        14356 : corrected PLL_ANALOG_REG bit fields defines
 *  157  mpeg      1.156       5/23/2005 8:08:34 PM   Bobby Bradford  CR(s) 
 *        14369 : Add Priority register for NU0 (configured by both systems and
 *         chip team) and add two new bitfields that are configured by both 
 *        systems and chip team.
 *  156  mpeg      1.155       5/23/2005 1:15:01 PM   Bobby Bradford  CR(s) 
 *        14039 : Add a few extry defines for setting up Tiled Memory Regions.
 *  155  mpeg      1.154       5/20/2005 5:34:33 PM   Angela Swartz   CR(s) 
 *        14356 : added new/modified register definitions for DRM, Denc, HDMI 
 *        and Pre scaler supported in Trinity Rev B
 *  154  mpeg      1.153       5/19/2005 1:51:30 PM   Bobby Bradford  CR(s) 
 *        14039 : Fixed a typo in TILE Address End Mask definition
 *  153  mpeg      1.152       5/13/2005 9:58:26 AM   Bobby Bradford  CR(s) 
 *        14039 : Add register definitions for new memory controller.  Make the
 *         code conditional such that Rev A gets the older set of definitions 
 *        while Rev B (and higher) get the new set of definitions.
 *  152  mpeg      1.151       5/11/2005 6:56:13 PM   Dave Aerne      CR(s) 
 *        14101 : added AMP_STREAM_CTRL_SYNC_ONLY defines. Takes the place of 
 *        unused external audio encode bit.
 *  151  mpeg      1.150       5/11/2005 4:47:49 PM   Bobby Bradford  CR(s) 
 *        14092 : Add new register definitions and bit field macros for new 
 *        clocks supported in Trinity Rev B
 *  150  mpeg      1.149       5/6/2005 1:27:46 PM    Bobby Bradford  CR(s) 
 *        14037 : Add compile-time error for CHIP_REV == AUTOSENSE (not 
 *        supported at this time, as we transition to REV_B).
 *  149  mpeg      1.148       5/3/2005 5:59:01 PM    Miles Bintz     CR(s) 
 *        13956 : added correct definitinos for physically_contiguous and added
 *         linux support to kal 
 *  148  mpeg      1.147       4/29/2005 5:31:42 PM   Dave Aerne      CR(s) 
 *        13946 : added defines for AMP DSP I/O registers.
 *  147  mpeg      1.146       4/26/2005 2:45:42 PM   LinLin Gao      CR(s) 
 *        13877 : Corrected APP_PORT_CTRL_OFFSET_MASK.
 *  146  mpeg      1.145       4/21/2005 3:59:17 PM   LinLin Gao      CR(s) 
 *        13826 : Added APP_PORT_DESC_COUNT and APP_STREAM_DESC_COUNT defines.
 *  145  mpeg      1.144       4/20/2005 2:49:32 PM   LinLin Gao      CR(s) 
 *        13810 : Added defines for APP Port Attenuation.
 *  144  mpeg      1.143       4/18/2005 7:35:48 PM   Dave Aerne      CR(s) 
 *        13790 : updated AMP_STREAM_CTRL_TS_FMT entry.
 *  143  mpeg      1.142       4/13/2005 6:48:09 PM   Xin Golden      CR(s) 
 *        13752 : modified the masks and shifts of the first and second pulse 
 *        count values in the PWM pulse register.
 *  142  mpeg      1.141       4/11/2005 5:44:57 PM   LinLin Gao      CR(s) 
 *        13725 : Modified APP_STR_CTRL_CHAN_MAP_RL_RR and 
 *        APP_STR_CTRL_CHAN_MAP_LL_LR to match APP microcode, not the Tempest 
 *        spec.
 *  141  mpeg      1.140       4/11/2005 9:30:18 AM   Tim White       CR(s) 
 *        13715 : Add #define for TSP DMA input race condition software 
 *        workaround.
 *        
 *        
 *  140  mpeg      1.139       4/7/2005 7:34:40 PM    Dave Aerne      CR(s) 
 *        13708 : added entries to AMP stream descriptor to support 
 *        get/set_unit_params().
 *  139  mpeg      1.138       4/6/2005 5:35:06 PM    LinLin Gao      CR(s) 
 *        13688 : Swapped APP channel mapping settings.
 *  138  mpeg      1.137       3/31/2005 12:48:03 PM  Angela Swartz   CR(s) 
 *        13614 : added a hardware bug #define DRM_HAS_OSD_XSTART_ON_ODD_BUG
 *  137  mpeg      1.136       3/28/2005 8:15:05 PM   Dave Aerne      CR(s) 
 *        13542 : updates for audio command descriptor and audio host interface
 *         registers.
 *  136  mpeg      1.135       3/25/2005 10:04:43 AM  Angela Swartz   CR(s) 
 *        13507 : corrected TVM_FL8_VDAC_MASK define from 0xf to 0xFF
 *  135  mpeg      1.134       3/25/2005 8:57:25 AM   Billy Jackman   CR(s) 
 *        13496 13500 : Added definitions for a pause display update control 
 *        bit in the video stream control register.  This allows the video 
 *        driver to prevent the video decoder from updating image page pointers
 *         in the DRM so the application may manipulate the displayed image if 
 *        necessary.
 *  134  mpeg      1.133       3/23/2005 8:19:06 PM   Billy Jackman   CR(s) 
 *        13459 : Add specifications for video stream control register 
 *        transport specification bit to select DVB or DirecTV decode options.
 *  133  mpeg      1.132       3/23/2005 9:22:37 AM   Dave Aerne      CR(s) 
 *        13429 : corrected bit position for spdif channel status ctrl within 
 *        app stream ctrl definition.
 *  132  mpeg      1.131       3/18/2005 5:12:10 PM   LinLin Gao      CR(s) 
 *        13390 13389 : Added APP endianship control defines. Fixed a typo in 
 *        APP_STR_FMT_DATA_FMT_MASK.
 *  131  mpeg      1.130       3/15/2005 3:02:16 PM   Matt Korte      CR(s) 
 *        13353 : Fixed macro definitions
 *        
 *        
 *  130  mpeg      1.129       3/15/2005 6:13:45 AM   Ian Mitchell    CR(s) 
 *        13345 : Fix DMA related macros.
 *        
 *  129  mpeg      1.128       3/15/2005 5:45:50 AM   Ian Mitchell    CR(s) 
 *        13342 : Fix CBUF related macros.
 *        
 *  128  mpeg      1.127       3/14/2005 11:38:21 PM  Miles Bintz     CR(s) 
 *        13338 : added size definitions for hw page table aperture, fixed 
 *        improperly formed macros: f(x) operates_on( (x) ) not_on( x )
 *  127  mpeg      1.126       3/10/2005 9:02:26 PM   Angela Swartz   CR(s) 
 *        13288 : added drm bug define DRM_HAS_VIDEO_START_ON_ODD_LINE_BUG
 *  126  mpeg      1.125       3/7/2005 10:32:51 AM   LinLin Gao      CR(s) 
 *        13242 : Added definitions for PCM down mix. Corrected 
 *        APP_PORT_CHAN_STAT_CAT_BROADCAST define.
 *  125  mpeg      1.124       3/4/2005 4:07:26 AM    Ian Mitchell    CR(s) 
 *        13025 : Added more TSP buffer defines and macros.
 *        
 *  124  mpeg      1.123       3/3/2005 11:13:37 AM   Steve Glennon   CR(s) 
 *        13217 : Added the RST_HARDWARE_PAGETABLE register definitions from 
 *        the spec.
 *        
 *        
 *  123  mpeg      1.122       3/2/2005 3:35:15 PM    LinLin Gao      CR(s) 
 *        13209 : Updated APP definitions.
 *  122  mpeg      1.121       2/25/2005 5:17:46 PM   Angela Swartz   CR(s) 
 *        13158 : added more boxster register definitions
 *  121  mpeg      1.120       2/23/2005 5:08:26 PM   Angela Swartz   CR(s) 
 *        13106 : renamed TVM_STEREO_SUM_FL11 register to be the same as in the
 *         spec
 *  120  mpeg      1.119       2/23/2005 4:47:05 PM   Larry Wang      CR(s) 
 *        13127 : Add pin mux definition for AV chip connected on SMC0 
 *        interface.
 *  119  mpeg      1.118       2/18/2005 4:19:42 PM   Larry Wang      CR(s) 
 *        13075 : Define pin mux setting for AV chip to use sync serial jack.
 *  118  mpeg      1.117       2/17/2005 11:50:51 AM  Angela Swartz   CR(s) 
 *        13046 : added internal RF Modulator register defines
 *  117  mpeg      1.116       2/17/2005 11:15:03 AM  Billy Jackman   CR(s) 
 *        11285 : Added bit definitions for video stream picture format 
 *        register.
 *  116  mpeg      1.115       2/17/2005 10:22:05 AM  Steve Glennon   CR(s) 
 *        13039 : Removed HAS_HDMI define
 *        
 *        Now has moved to hardware config item, default defined to YES
 *        
 *        
 *  115  mpeg      1.114       2/16/2005 3:36:29 PM   Ian Mitchell    CR(s) 
 *        13026 : New DMA definitions and macros. Also new buffer descriptor 
 *        manipulation macros.
 *        
 *  114  mpeg      1.113       2/3/2005 3:56:04 PM    Tim White       CR(s) 
 *        12894 : Add expected video decoder in-band command set.  This is the 
 *        Rio command set which
 *        may change for Edwards once implemented.
 *        
 *  113  mpeg      1.112       2/3/2005 12:09:10 PM   Billy Jackman   CR(s) 
 *        11815 : Updated bit definitions for the video codec control register.
 *  112  mpeg      1.111       1/31/2005 9:14:40 PM   Billy Jackman   CR(s) 
 *        11815 : Updated definition of video stream control register based on 
 *        latest Tempest specification.
 *  111  mpeg      1.110       1/28/2005 3:22:44 PM   Regina Joiner   CR(s) 
 *        12858 : Removed TSP DMA Interrupt Enable and Status registers from 
 *        file.  These aren't meant for host control.  
 *  110  mpeg      1.109       1/27/2005 6:08:56 PM   Regina Joiner   CR(s) 
 *        12827 : Added definitions for DMA Interrupt Enable register and DMA 
 *        Interrupt Status register.
 *  109  mpeg      1.108       1/21/2005 10:37:30 AM  Xin Golden      CR(s) 
 *        12710 : modified the smart card ATIME register.
 *  108  mpeg      1.107       1/17/2005 4:50:47 PM   Xin Golden      CR(s) 
 *        12059 : modified some smart card registers.
 *  107  mpeg      1.106       1/7/2005 1:44:34 PM    Xin Golden      CR(s) 
 *        12059 : added more smart card related definitions.
 *  106  mpeg      1.105       1/3/2005 10:47:45 AM   Angela Swartz   CR(s) 
 *        11877 : modified some TV Encoder register defines
 *  105  mpeg      1.104       12/29/2004 12:40:54 PM Steve Glennon   CR(s) 
 *        12326 : Modified minimum OSD width and height to 2x2
 *        
 *        This is to allow creation of these small areas under HDI 4.2. They 
 *        are only created in tests, not in real applications.
 *        
 *        
 *  104  mpeg      1.103       12/22/2004 6:42:28 PM  Steve Glennon   CR(s) 
 *        12281 : Added IR Remote register definition section and Pulse Timer 
 *        register definition section
 *        
 *        
 *  103  mpeg      1.102       12/18/2004 8:38:59 PM  Adrian Kwong    CR(s) 
 *        12204 : Added PCI_ATA definitions for PATA driver
 *  102  mpeg      1.101       12/14/2004 11:47:31 AM Miles Bintz     CR(s) 
 *        12097 : typedef's needed to be wrapped in #ifndef __assembly__ so 
 *        that trinity.h can be used in linux-related assembly files
 *  101  mpeg      1.100       12/10/2004 10:17:48 AM Xin Golden      CR(s) 
 *        12059 12060 : added register definitions for smart card.
 *  100  mpeg      1.99        12/2/2004 10:46:12 AM  Dave Aerne      CR(s) 
 *        11917 11918 : added defintion for 
 *        AMP_DSP_UCODE_CONSTANTS_ADDRESS_REG.
 *  99   mpeg      1.98        11/30/2004 3:48:48 PM  Angela Swartz   CR(s) 
 *        11857 11856 : added definition for CNXT_DRM_NUM_LINE_INTE
 *  98   mpeg      1.97        11/9/2004 5:46:17 PM   Xin Golden      CR(s) 
 *        11570 11571 : added definition of the graphics max. source patch X 
 *        extents.
 *  97   mpeg      1.96        11/9/2004 4:42:42 PM   Xin Golden      CR(s) 
 *        11568 11569 : added format definitions for graphics.
 *  96   mpeg      1.95        10/22/2004 6:31:25 PM  Angela Swartz   CR(s) 
 *        10496 : added #define for DRM wipe bug and wipe RINIT bit definitions
 *  95   mpeg      1.94        10/20/2004 12:34:09 PM Angela Swartz   CR(s) 
 *        11142 : added definition for DRM_HAS_COEFF_CORRUPTION_BUG used by DRM
 *         driver
 *  94   mpeg      1.93        9/30/2004 8:15:44 AM   Billy Jackman   CR(s) 
 *        10832 : Added definition of VIDEO_UCODE_UPDATES_DRM.
 *  93   mpeg      1.92        9/30/2004 8:02:34 AM   Ian Mitchell    CR(s) 
 *        10828 : New definitions and macros for mapping on to MSR buffers.
 *        
 *  92   mpeg      1.91        9/23/2004 3:51:10 PM   Dave Aerne      CR(s) 
 *        10648 : updates to AMP defines.
 *  91   mpeg      1.90        9/22/2004 7:42:57 PM   Dave Aerne      CR(s) 
 *        10629 : updates and additions for AMP defines.
 *  90   mpeg      1.89        9/20/2004 5:03:10 PM   Tim Ross        CR(s) 
 *        9836 : Changed some APP definitions.
 *  89   mpeg      1.88        9/13/2004 10:03:44 AM  Billy Jackman   CR(s) 
 *        10387 : Back out clock generation changes that caused HD decode to 
 *        fail.
 *  88   mpeg      1.87        9/10/2004 1:38:02 PM   Tim Ross        CR(s) 
 *        9836 : Corrected APP attenuation macro.
 *  87   mpeg      1.86        9/10/2004 1:29:45 PM   Tim Ross        CR(s) 
 *        9836 : Changed APP attenuation macro.
 *  86   mpeg      1.85        9/9/2004 9:38:39 AM    Billy Jackman   CR(s) 
 *        10387 : Added definitions for DRMS_REQUIRE_SAME_PLL and 
 *        MC_REQUIRES_LOW_JITTER_PLL.
 *  85   mpeg      1.84        9/8/2004 9:57:25 AM    Billy Jackman   CR(s) 
 *        10386 : Modified VCO values for MPG0 and MPG1 to both be 594 MHz.  
 *        Changed divider values for clock sources to match up with the new VCO
 *         values.
 *  84   mpeg      1.83        9/8/2004 8:09:11 AM    Billy Jackman   CR(s) 
 *        10239 : Fix a bug in HW_BUFFER_SPACE_AVAILABLE that caused an empty 
 *        buffer to be treated as full and report no space.
 *  83   mpeg      1.82        9/2/2004 4:35:23 PM    Tim Ross        CR(s) 
 *        10336 : Changed APP stream control bit positions for frames/buffer, 
 *        channels/buffer, 
 *        left & right channel #'s to match APP & AMP microcode versions.
 *  82   mpeg      1.81        9/1/2004 10:03:29 AM   Dave Wilson     CR(s) 
 *        10296 : Added definitions for DDR_MC_PRIORITY_CAP_REG.
 *  81   mpeg      1.80        8/31/2004 2:37:23 PM   Dave Wilson     CR(s) 
 *        10293 : Corrected the value of IMG_HEIGHT_MASK. Old value was wrong 
 *        resulting in corruption of OSD regions in some cases depending upon 
 *        their height.
 *  80   mpeg      1.79        8/31/2004 11:44:00 AM  Tim Ross        CR(s) 
 *        9836 : Correct APP definitions according to latest tempest spec.
 *  79   mpeg      1.78        8/28/2004 3:22:19 PM   Dave Aerne      CR(s) 
 *        9399 : corrections to APP_STR_CTRL defines per latest tempest spec.
 *  78   mpeg      1.77        8/26/2004 4:33:13 PM   Angela Swartz   CR(s) 
 *        10019 : Corrected an error where the DRM composite mode define and 
 *        seperate mode define were swapped
 *  77   mpeg      1.76        8/26/2004 9:08:59 AM   Billy Jackman   CR(s) 
 *        10234 : Define DRM_HAS_VIDEO_DISABLE_BUG for Trinity.
 *  76   mpeg      1.75        8/25/2004 1:44:11 PM   Tim Ross        CR(s) 
 *        9836 : Added more APP defs.
 *  75   mpeg      1.74        8/24/2004 6:26:09 PM   Dave Aerne      CR(s) 
 *        9399 : additions and corrections for AMP defines.
 *  74   mpeg      1.73        8/24/2004 4:10:14 PM   Tim Ross        CR(s) 
 *        9836 : Updated APP definitions to match Trinity spec changes.
 *  73   mpeg      1.72        8/24/2004 11:23:47 AM  Angela Swartz   CR(s) 
 *        10019 : deleted CTL-F that was accidently inserted in the fix 
 *        description
 *  72   mpeg      1.71        8/24/2004 11:20:15 AM  Angela Swartz   CR(s) 
 *        10019 : added OSD prefetch reset enable bit defines;
 *        removed DRM interrupt status bits for the individual planes. There 
 *        are no such bits exist according to the hardware engineer.
 *  71   mpeg      1.70        8/20/2004 7:02:55 PM   Billy Jackman   CR(s) 
 *        9964 : Add definitions for fields in the sequence/format stream 
 *        register.
 *  70   mpeg      1.69        8/19/2004 7:10:30 PM   Dave Aerne      CR(s) 
 *        9399 : correction to bit position define for AMP_INT_UCODE_INT.
 *  69   mpeg      1.68        8/19/2004 2:11:43 PM   Craig Dry       CR(s) 
 *        10130 : Update registers & fields per trinity specs. Final batch for 
 *        this CR.
 *  68   mpeg      1.67        8/18/2004 6:18:03 PM   Craig Dry       CR(s) 
 *        10130 : Update regisers & fields per trinity specs. 3rd batch of 
 *        changes for this CR.
 *  67   mpeg      1.66        8/18/2004 3:27:55 PM   Craig Dry       CR(s) 
 *        10130 : Update registers & fields per trinity specs. 2nd batch of 
 *        changes for this CR.
 *  66   mpeg      1.65        8/18/2004 12:55:50 PM  Dave Aerne      CR(s) 
 *        9399 : updates to AMP definitions.
 *  65   mpeg      1.64        8/17/2004 9:38:46 PM   Joe Kroesche    CR(s) 
 *        9839 : fixed problem with port bit definition in TSS block
 *  64   mpeg      1.63        8/17/2004 5:31:44 PM   Craig Dry       CR(s) 
 *        10130 : Update registers & fields to trinity specs.  Doing changes in
 *         batches, so more are coming.
 *  63   mpeg      1.62        8/17/2004 3:34:01 PM   Billy Jackman   CR(s) 
 *        10127 : Updated register offsets in video stream definition to match 
 *        latest specification.
 *  62   mpeg      1.61        8/17/2004 3:01:06 PM   Joe Kroesche    CR(s) 
 *        10126 : updated some register definitions in TSS block
 *  61   mpeg      1.60        8/17/2004 9:26:29 AM   Ganesh Banghar  CR(s) 
 *        9860 : Removed unused definitions used for Initial demux development.
 *        
 *  60   mpeg      1.59        8/16/2004 5:16:49 PM   Dave Wilson     CR(s) 
 *        10090 : Added DDR controller tiled region control register 
 *        definitions.
 *  59   mpeg      1.58        8/13/2004 8:22:58 PM   Angela Swartz   CR(s) 
 *        10019 : removed some extra parenthese in some DRM register defines
 *  58   mpeg      1.57        8/13/2004 5:57:20 PM   Dave Wilson     CR(s) 
 *        10096 : Added definitions for PLL_SREG_MODE_REG - the system 
 *        registers mode register.
 *  57   mpeg      1.56        8/13/2004 1:42:12 PM   Tim Ross        CR(s) 
 *        9836 : Added APP_PORT_SAMP_RATE_CLK_MULT_xxxxx.
 *  56   mpeg      1.55        8/12/2004 1:57:55 PM   Joe Kroesche    CR(s) 
 *        9869 : deleted everything in the unverified section.  It was already 
 *        compiled out so this should not affect anything.
 *  55   mpeg      1.54        8/11/2004 11:20:58 AM  Angela Swartz   CR(s) 
 *        10019 : corrected a mask define error for DRM_BLD_DSEL_REG and 
 *        corrected the corresponding blending value for the planes
 *  54   mpeg      1.53        8/10/2004 7:02:18 PM   Joe Kroesche    CR(s) 
 *        9869 : moved remaining needed peripheral blocks to verified section, 
 *        and
 *        changed build time macro to no longer build the unverified blocks
 *        (so these are compiled out of the code)
 *  53   mpeg      1.52        8/10/2004 4:24:16 PM   Dave Aerne      CR(s) 
 *        9399 : updates for AMP defines.
 *  52   mpeg      1.51        8/10/2004 2:14:31 PM   Billy Jackman   CR(s) 
 *        10041 : Change video stream descriptors to be offset from BSP RAM 
 *        instead of MPEG shared RAM.
 *  51   mpeg      1.50        8/10/2004 1:44:27 PM   Joe Kroesche    CR(s) 
 *        9869 : moved APP and TSP definitions into the verified section
 *  50   mpeg      1.49        8/9/2004 8:36:36 PM    Joe Kroesche    CR(s) 
 *        9869 : moved HSX control, and IIC blocks into the verified section
 *  49   mpeg      1.48        8/9/2004 1:53:17 PM    Joe Kroesche    CR(s) 
 *        9869 : fixed error in function status register address
 *  48   mpeg      1.47        8/9/2004 1:03:48 PM    Joe Kroesche    CR(s) 
 *        9869 : verified large amounts of the peripheral registers and moved 
 *        them to
 *        the verified section
 *  47   mpeg      1.46        8/8/2004 2:57:50 PM    Billy Jackman   CR(s) 
 *        9777 : Change some Tempest MVP definitions to be specific to video.
 *  46   mpeg      1.45        8/7/2004 8:28:15 PM    Angela Swartz   CR(s) 
 *        9937 : updated TVENC register defines
 *  45   mpeg      1.44        8/7/2004 1:08:06 PM    Dave Wilson     CR(s) 
 *        9996 : Got rid of all labels I can find that still refer to register 
 *        addresses in Brazos or Wabash. Any XXX_BASE value that doesn't seem 
 *        to have a Trinity equivalent is now set to 0xFFFFFFFF which will 
 *        cause any code trying to use it to generate a compiler error 
 *        (assuming it is used with an offset, you get an constant overflow 
 *        error or warning). Offsets that do have a Trinity equivalent have 
 *        been checked against the Trinity address map. Note, however, that 
 *        register content definitions outside the VERIFIED section of the file
 *         are still suspect!
 *  44   mpeg      1.43        8/6/2004 4:52:05 PM    Dave Wilson     CR(s) 
 *        9990 : Corrected PWM_BASE. This had been set to the old Brazos value 
 *        which was not working too well on Trinity.
 *  43   mpeg      1.42        8/6/2004 2:01:13 PM    Dave Wilson     CR(s) 
 *        9982 : Added macros to allow the ISA descriptor and device base 
 *        addresses to be determined based upon a descriptor number.
 *  42   mpeg      1.41        8/4/2004 4:35:32 PM    Tim Ross        CR(s) 
 *        9836 : Added more APP definitions.
 *  41   mpeg      1.40        8/4/2004 3:00:36 PM    Dave Wilson     CR(s) 
 *        9961 : Added comment clarifying the meaning of NCA_BASE. Unlike 
 *        Brazos and previous chips, Trinity's "non-cached" RAM aperture is not
 *         uncached by default and software must configure it if this is 
 *        required.
 *  40   mpeg      1.39        8/3/2004 9:47:27 AM    Angela Swartz   CR(s) 
 *        9835 : added PLL_ENC_CTRL_REG
 *  39   mpeg      1.38        8/2/2004 4:18:07 PM    Tim Ross        CR(s) 
 *        9836 : Added PLL_NUM_AUD_CLKS.
 *  38   mpeg      1.37        8/2/2004 3:29:20 PM    Tim Ross        CR(s) 
 *        9836 : Added PLL_AUD_DIV_REG and PLL_AUD_SELECT_REG definitions. 
 *  37   mpeg      1.36        7/29/2004 4:06:48 PM   Angela Swartz   CR(s) 
 *        9835 : updated TV Encoder section
 *  36   mpeg      1.35        7/29/2004 3:59:46 PM   Joe Kroesche    CR(s) 
 *        9869 : moved DRM, tv ENC, and function killer blocks to "verified"
 *  35   mpeg      1.34        7/28/2004 4:47:53 PM   Craig Dry       CR(s) 
 *        9646 : Change Memory Delay register definitions.
 *  34   mpeg      1.33        7/27/2004 9:05:48 PM   Joe Kroesche    CR(s) 
 *        9869 : moved GXA definitions to the verified section
 *  33   mpeg      1.32        7/26/2004 10:34:31 PM  Joe Kroesche    CR(s) 
 *        9869 : moved some sections from unverified to verified
 *        reorganized some of the definitions and added some comments for 
 *        guidance
 *        about where other sections should go
 *  32   mpeg      1.31        7/26/2004 5:23:54 PM   Tim Ross        CR(s) 
 *        9836 : Added more APP definitions.
 *  31   mpeg      1.30        7/26/2004 4:55:45 PM   Dave Aerne      CR(s) 
 *        9399 : additions for audio (AMP) defines.
 *  30   mpeg      1.29        7/26/2004 1:50:44 PM   Dave Aerne      CR(s) 
 *        9399 : updates for audio (AMP) defines.
 *  29   mpeg      1.28        7/26/2004 12:17:12 PM  Ganesh Banghar  CR(s) 
 *        9860 : Brackets missing for definitions 
 *        PLL_LOCK_CMD_REG,PLL_LOCK_STAT_REG.
 *  28   mpeg      1.27        7/25/2004 9:55:35 PM   Joe Kroesche    CR(s) 
 *        9839 : added definitions for TSS
 *        ifdefd out a double definition of APP status reg
 *        modified APP reg definition that was based on AMP base value
 *        created verified and unverified sections, and moved TSS and APP into 
 *        verified
 *        section
 *  27   mpeg      1.26        7/23/2004 6:20:45 PM   Tim Ross        CR(s) 
 *        9836 : Removed AUD_ definitions.
 *        Added APP_ definitions for PCM module.
 *  26   mpeg      1.25        7/22/2004 1:24:49 PM   Angela Swartz   CR(s) 
 *        9835 : Added the function killer register defines and updated HDMI 
 *        register defines
 *  25   mpeg      1.24        7/22/2004 12:29:26 PM  Dave Aerne      CR(s) 
 *        9399 : added more defines for audio
 *  24   mpeg      1.23        7/20/2004 7:22:28 PM   Dave Aerne      CR(s) 
 *        9399 : added audio tempest defines.
 *  23   mpeg      1.22        7/18/2004 8:27:11 PM   Dave Aerne      CR(s) 
 *        9399 : added defines for audio driver
 *  22   mpeg      1.21        7/16/2004 12:52:11 PM  Dave Aerne      CR(s) 
 *        9399 : Working with Dave Wilson, ifdef out rio-specific 'Hardware 
 *        buffer addresses and sizes' defines. Also relocated NUM_OF_GPIO 
 *        defines to top of file.
 *  21   mpeg      1.20        7/15/2004 10:37:23 AM  Ian Mitchell    CR(s) 
 *        9761 : Add defines for the MPEG shared memory registers.
 *        
 *  20   mpeg      1.19        7/12/2004 4:46:16 PM   Craig Dry       CR(s) 
 *        9646 : Added bit field definitions to control memory timing 
 *        (DDR_CNTL_RD_VALID*).
 *  19   mpeg      1.18        7/12/2004 8:12:36 AM   Billy Jackman   CR(s) 
 *        9038 : Added more specifications for Tempest video.
 *  18   mpeg      1.17        7/6/2004 11:03:29 AM   Angela Swartz   CR(s) 
 *        8243 : added TVENC register defines
 *  17   mpeg      1.16        6/25/2004 11:22:30 AM  Billy Jackman   CR(s) 
 *        9038 : Add some more Tempest video definitions.
 *  16   mpeg      1.15        6/23/2004 11:03:11 AM  Ganesh Banghar  CR(s) 
 *        9139 : Mapped actual defined tempest register definitions for demux 
 *        registers.
 *  15   mpeg      1.14        6/22/2004 3:07:31 PM   Angela Swartz   CR(s) 
 *        8493 : Added macros for rgb/ycrcb masks and shifts for DRM palette 
 *        entries
 *  14   mpeg      1.13        6/15/2004 5:51:06 PM   Billy Jackman   CR(s) 
 *        9284 : Change interrupt specifications to match Trinity.
 *  13   mpeg      1.12        6/15/2004 10:36:19 AM  Craig Dry       CR(s) 
 *        9470 : Add defines fo HSX Requester Paramater RAM.  This is a 
 *        subcomponent of the Memory Controller(DDR_RPR_*).
 *  12   mpeg      1.11        6/15/2004 8:43:53 AM   Angela Swartz   CR(s) 
 *        8493 : changed/added DRM register defines
 *  11   mpeg      1.10        6/11/2004 1:07:29 PM   Billy Jackman   CR(s) 
 *        9284 : Added some Tempest definitions to support video.
 *  10   mpeg      1.9         6/9/2004 11:31:47 AM   Xin Golden      CR(s) 
 *        7430 : added max gxa unit number for trinity.
 *  9    mpeg      1.8         6/4/2004 4:24:38 PM    Xin Golden      CR(s) 
 *        7430 : updated GXA registers.
 *  8    mpeg      1.7         6/4/2004 2:15:06 PM    Craig Dry       CR(s) 
 *        9359 : Add bit definitions for Trinity PIT registers.
 *  7    mpeg      1.6         6/1/2004 11:48:57 AM   Billy Jackman   CR(s) 
 *        9284 : Remove use of NUM_PARSERS define.
 *  6    mpeg      1.5         5/24/2004 8:45:52 AM   Billy Jackman   CR(s) 
 *        9284 : Begin re-formatting for Trinity.  Modified definition of 
 *        TSP_HOST_INT_ENABLE_MASK.
 *  5    mpeg      1.4         5/11/2004 10:48:17 AM  Ganesh Banghar  CR(s) 
 *        9139 : replaced definition DPS_NUM_DEMUXES to TSP_NUM_DEMUXES to 
 *        allow HWBUF_TOP to be valid for compilation.
 *  4    mpeg      1.3         5/10/2004 9:46:07 AM   Ganesh Banghar  CR(s) 
 *        9139 : Added Demux Register definitions.
 *  3    mpeg      1.2         4/29/2004 2:22:51 PM   Angela Swartz   CR(s) 
 *        8493 : updated some DRM register defs
 *  2    mpeg      1.1         4/12/2004 12:09:31 PM  Angela Swartz   CR(s) 
 *        8493 : update DRM registers
 *        
 *  1    mpeg      1.0         3/29/2004 9:04:48 PM   Joe Kroesche    CR(s) 
 *        8697 : trinity chip header (for C)
 * $
 *
 ******************************************************************************/


