/************************************************************************
File Name   : sti5517.h

Description : System-wide devices header file for the STi5517.
              These definitions are CPU specific.

Copyright (C) 2002 STMicroelectronics

History     :

    07nov02	Created initial version, based upon sti5517.h.

Reference   :

************************************************************************/

#ifndef __STI5517_H
#define __STI5517_H

#include <device.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Memory  ----------------------------------------------------------------- */

#define ST5517_MEMSTART                       0x80000140
#define ST5517_INTERNAL_MEMORY_BASE           ST5517_MEMSTART
#define ST5517_INTERNAL_MEMORY_END            0x80002000

/* SRAM */
#define ST5517_INTERNAL_MEMORY_SIZE    (ST5517_INTERNAL_MEMORY_END - ST5517_INTERNAL_MEMORY_BASE)

/* INTERRUPTS  ------------------------------------------------------------- */

/* Base address */
#define ST5517_INTC_BASE_ADDRESS              0x20000000
#define ST5517_ILC_BASE_ADDRESS               0x20111000

/* Interrupt quantities */
#define ST5517_NUM_INTERRUPTS                 53
#define ST5517_NUM_INTERRUPT_LEVELS           16
#define ST5517_INTERRUPT_INPUTS_OFFSET        0x80

/* Externally sourced interrupt numbers */
#define ST5517_EXTERNAL0_INTERRUPT            48
#define ST5517_EXTERNAL1_INTERRUPT            49
#define ST5517_EXTERNAL2_INTERRUPT            50
#define ST5517_EXTERNAL3_INTERRUPT            51
#define ST5517_EXTERNAL4_INTERRUPT            52

/* SYSTEM DEVICES (in alphabetical order) ---------------------------------- */

/* 1284 -------------------------------------------------------------------- */

/* DMA base address */
#define ST5517_I1284_BASE_ADDRESS             0x20125000

/* Interrupt Number */
#define ST5517_I1284_INTERRUPT                12

/* ASC --------------------------------------------------------------------- */

/* Base addresses */
#define ST5517_ASC0_BASE_ADDRESS              0x20103000
#define ST5517_ASC1_BASE_ADDRESS              0x20104000
#define ST5517_ASC2_BASE_ADDRESS              0x20105000
#define ST5517_ASC3_BASE_ADDRESS              0x20106000
#define ST5517_ASC4_BASE_ADDRESS              0x20114000

/* Interrupt numbers */
#define ST5517_ASC4_INTERRUPT                 35
#define ST5517_ASC3_INTERRUPT                 7
#define ST5517_ASC2_INTERRUPT                 8
#define ST5517_ASC1_INTERRUPT                 9
#define ST5517_ASC0_INTERRUPT                 10

/* AUDIO ------------------------------------------------------------------- */

/* Decoder */
#define ST5517_AUDIO_BASE_ADDRESS             0x00000800
#define ST5517_AUDIO_INTERRUPT                22

/* Interface Config */
#define ST5517_AUDIO_IF_BASE_ADDRESS          0x20500000

#define ST5517_AUDIO_CD_FIFO_BASE_ADDRESS     0x00007000

/* BLOCKMV ----------------------------------------------------------------- */
/* Not present on 5517 */

/* CACHE ------------------------------------------------------------------- */

#define ST5517_ICACHE_BASE_ADDRESS            0x30004000
#define ST5517_DCACHE_BASE_ADDRESS            0x30005000
#define ST5517_CACHE_BASE_ADDRESS             ST5517_ICACHE_BASE_ADDRESS 

/* CFG   ------------------------------------------------------------------- */

#define ST5517_CFG_BASE_ADDRESS               0x20010000

/* CLOCK GENERATOR---------------------------------------------------------- */

#define ST5517_CKG_BASE_ADDRESS               0x20013000

/* DCU --------------------------------------------------------------------- */

#define ST5517_DCU_BASE_ADDRESS               0x30003000

/* DENC -------------------------------------------------------------------- */

/* Base address */
#define ST5517_DENC_BASE_ADDRESS              0x00001800

/* EMI --------------------------------------------------------------------- */

#define ST5517_EMI_BASE_ADDRESS               0x20200000

/* LLI --------------------------------------------------------------------- */

/* Base address */
#define ST5517_LLI_BASE_ADDRESS               0x20300000

/* LOW POWER --------------------------------------------------------------- */

#define ST5517_LPC_BASE_ADDRESS               0x20100000

/* MAFE -------------------------------------------------------------------- */

/* Base address */
#define ST5517_MAFE_BASE_ADDRESS              0x20113000

/* Interrupt number */
#define ST5517_MAFE_INTERRUPT                 16 
    
/* PIO --------------------------------------------------------------------- */

/* Base addresses */
#define ST5517_PIO0_BASE_ADDRESS              0x2010C000
#define ST5517_PIO1_BASE_ADDRESS              0x2010D000
#define ST5517_PIO2_BASE_ADDRESS              0x2010E000
#define ST5517_PIO3_BASE_ADDRESS              0x2010F000
#define ST5517_PIO4_BASE_ADDRESS              0x20110000
#define ST5517_PIO5_BASE_ADDRESS              0x20112000

/* Interrupt numbers */
#define ST5517_PIO0_INTERRUPT                 0
#define ST5517_PIO1_INTERRUPT                 1
#define ST5517_PIO2_INTERRUPT                 2
#define ST5517_PIO3_INTERRUPT                 3
#define ST5517_PIO4_INTERRUPT                 4
#define ST5517_PIO5_INTERRUPT                 17

/* PTI --------------------------------------------------------------------- */

/* Base address */
#define ST5517_PTI_BASE_ADDRESS               0x20020000
/* alias for 5514 compatibilty */
#define ST5517_PTIA_BASE_ADDRESS              ST5517_PTI_BASE_ADDRESS

/* Interrupt numbers */
#define ST5517_PTI_INTERRUPT                  14
/* alias for 5514 compatibilty */
#define ST5517_PTIA_INTERRUPT                 ST5517_PTI_INTERRUPT

/* NDS interrupts */
#define ST5517_NDS_INTERRUPT                  15
/* alias for 5514 compatibilty */
#define ST5517_NDSA_INTERRUPT                 ST5517_NDS_INTERRUPT

/* PWM --------------------------------------------------------------------- */

/* Base addresses */
#define ST5517_PWM_BASE_ADDRESS               0x2010B000
#define ST5517_COUNTER_BASE_ADDRESS           ST5517_PWM_BASE_ADDRESS

/* Interrupt number */
#define ST5517_PWM_INTERRUPT                  11
#define ST5517_COUNTER_INTERRUPT              ST5517_PWM_INTERRUPT

/* SMART ------------------------------------------------------------------- */

/* Base addresses */
#define ST5517_SC0_BASE_ADDRESS               0x20107000
#define ST5517_SC1_BASE_ADDRESS               0x20108000

/* SSC (I2C) --------------------------------------------------------------- */

/* Base addresses */
#define ST5517_SSC0_BASE_ADDRESS              0x20109000
#define ST5517_SSC1_BASE_ADDRESS              0x2010A000

/* Interrupt numbers */
#define ST5517_SSC0_INTERRUPT                 5
#define ST5517_SSC1_INTERRUPT                 6

/* SUB PICTURE ------------------------------------------------------------- */

#define ST5517_SUBP_BASE_ADDRESS              0x00001000
#define ST5517_SUBP_CD_FIFO_BASE_ADDRESS      0x00004000

/* TSMUX ------------------------------------------------------------------- */

/* Base address */
#define ST5517_TSMUX_BASE_ADDRESS             0x20400000

/* TTX --------------------------------------------------------------------- */

/* DMA base address */
#define ST5517_TTX_BASE_ADDRESS               0x20124000

/* Interrupt number */
#define ST5517_TTX_INTERRUPT                  13

/* PCP (Lite) -------------------------------------------------------------- */

/* Base address */
#define ST5517_PCPL_BASE_ADDRESS              0x2001A000

/* Interrupt number */
#define ST5517_PCPL_INTERRUPT                 37

/* VIDEO ------------------------------------------------------------------- */

/* Base address */
#define ST5517_VIDEO_BASE_ADDRESS             0x00000000

#define ST5517_VIDEO_CD_FIFO_BASE_ADDRESS     0x00006000

/* Interrupt number */
#define ST5517_VIDEO_INTERRUPT                21

/* GPDMA ------------------------------------------------------------------- */
/* Not present on 5517 */

/* FDMA -------------------------------------------------------------------- */

/* Base address */
#define ST5517_FDMA_BASE_ADDRESS              0x20008000

/* Interrupt number */
#define ST5517_FDMA_INTERRUPT                 38

/* IRBLASTER --------------------------------------------------------------- */

/* Base address */
#define ST5517_IRB_BASE_ADDRESS         0x20115000

/* Interrupt number */
#define ST5517_IRB_INTERRUPT            18
#define ST5517_IR_WAKEUP_INTERRUPT      ST5517_EXTERNAL4_INTERRUPT


/* IRDAC ------------------------------------------------------------------- */
/* Not present on 5517 */

/* DES --------------------------------------------------------------------- */
/* Not present on 5517 */

/* HDDi -------------------------------------------------------------------- */
/* Not present on 5517 */

/*****************************************************************************
             WRAPPER LAYER FOR BACKWARDS-COMPATIBILITY ONLY
*****************************************************************************/

#if !defined (REMOVE_GENERIC_ADDRESSES) || defined(USE_5517_GENERIC_ADDRESSES)

/* Memory  ----------------------------------------------------------------- */

#ifndef ST20_MEMSTART
#define ST20_MEMSTART                   ST5517_MEMSTART
#endif
#ifndef ST20_INTERNAL_MEMORY_BASE
#define ST20_INTERNAL_MEMORY_BASE       ST5517_MEMSTART
#endif
#ifndef ST20_INTERNAL_MEMORY_END
#define ST20_INTERNAL_MEMORY_END        ST5517_INTERNAL_MEMORY_END
#endif

/* SRAM */
#ifndef ST20_INTERNAL_MEMORY_SIZE
#define ST20_INTERNAL_MEMORY_SIZE       (ST5517_INTERNAL_MEMORY_END - ST5517_INTERNAL_MEMORY_BASE)
#endif

/* INTERRUPT CONTROLLER ---------------------------------------------------- */

/* Base address */
#ifndef INTERRUPT_CONTROLLER_BASE
#define INTERRUPT_CONTROLLER_BASE       ST5517_INTC_BASE_ADDRESS
#endif
#ifndef INTERRUPT_LEVEL_BASE
#define INTERRUPT_LEVEL_BASE            ST5517_ILC_BASE_ADDRESS
#endif
#ifndef INTERRUPT_LEVEL_CONTROLLER_BASE
#define INTERRUPT_LEVEL_CONTROLLER_BASE ST5517_ILC_BASE_ADDRESS
#endif

/* Offsets */
#ifndef INTERRUPT_EXEC_REGISTER
#define INTERRUPT_EXEC_REGISTER         (ST5517_INTC_BASE_ADDRESS + 0x040)
#endif

/* Interrupt quantities */
#ifndef INTERRUPT_NUMBERS
#define INTERRUPT_NUMBERS               ST5517_NUM_INTERRUPTS
#endif
#ifndef INTERRUPT_LEVELS
#define INTERRUPT_LEVELS                ST5517_NUM_INTERRUPT_LEVELS
#endif

/* Offset (word) of "Input Interrupts" register */
#ifndef INTERRUPT_INPUTS_OFFSET
#define INTERRUPT_INPUTS_OFFSET         ST5517_INTERRUPT_INPUTS_OFFSET
#endif

/* Externally sourced interrupt numbers */
#ifndef EXTERNAL_0_INTERRUPT
#define EXTERNAL_0_INTERRUPT            ST5517_EXTERNAL0_INTERRUPT
#endif
#ifndef EXTERNAL_1_INTERRUPT
#define EXTERNAL_1_INTERRUPT            ST5517_EXTERNAL1_INTERRUPT
#endif
#ifndef EXTERNAL_2_INTERRUPT
#define EXTERNAL_2_INTERRUPT            ST5517_EXTERNAL2_INTERRUPT
#endif
#ifndef EXTERNAL_3_INTERRUPT
#define EXTERNAL_3_INTERRUPT            ST5517_EXTERNAL3_INTERRUPT
#endif
#ifndef EXTERNAL_4_INTERRUPT
#define EXTERNAL_4_INTERRUPT            ST5517_EXTERNAL4_INTERRUPT
#endif

/* SYSTEM DEVICES (in alphabetical order) ---------------------------------- */

/* 1284 ------------------------------------------------------------------- */

/* DMA base address */
#ifndef P1284_BASE_ADDRESS
#define P1284_BASE_ADDRESS              ST5517_I1284_BASE_ADDRESS
#endif

/* Interrupt Number */
#ifndef ST1284_INTERRUPT
#define ST1284_INTERRUPT                ST5517_I1284_INTERRUPT
#endif

/* ASC --------------------------------------------------------------------- */

/* Base addresses */
#ifndef ASC_0_BASE_ADDRESS
#define ASC_0_BASE_ADDRESS              ST5517_ASC0_BASE_ADDRESS
#endif
#ifndef ASC_1_BASE_ADDRESS
#define ASC_1_BASE_ADDRESS              ST5517_ASC1_BASE_ADDRESS
#endif
#ifndef ASC_2_BASE_ADDRESS
#define ASC_2_BASE_ADDRESS              ST5517_ASC2_BASE_ADDRESS
#endif
#ifndef ASC_3_BASE_ADDRESS
#define ASC_3_BASE_ADDRESS              ST5517_ASC3_BASE_ADDRESS
#endif
#ifndef ASC_4_BASE_ADDRESS
#define ASC_4_BASE_ADDRESS              ST5517_ASC4_BASE_ADDRESS
#endif

/* Interrupt numbers */
#ifndef ASC_4_INTERRUPT
#define ASC_4_INTERRUPT                 ST5517_ASC4_INTERRUPT
#endif
#ifndef ASC_3_INTERRUPT
#define ASC_3_INTERRUPT                 ST5517_ASC3_INTERRUPT
#endif
#ifndef ASC_2_INTERRUPT
#define ASC_2_INTERRUPT                 ST5517_ASC2_INTERRUPT
#endif
#ifndef ASC_1_INTERRUPT
#define ASC_1_INTERRUPT                 ST5517_ASC1_INTERRUPT
#endif
#ifndef ASC_0_INTERRUPT
#define ASC_0_INTERRUPT                 ST5517_ASC0_INTERRUPT
#endif

/* AUDIO ------------------------------------------------------------------- */

/* Base addresses for decoder */
#ifndef AUDIO_BASE_ADDRESS
#define AUDIO_BASE_ADDRESS              ST5517_AUDIO_BASE_ADDRESS
#endif

/* Base address for interface configuration */
#ifndef AUDIO_IF_BASE_ADDRESS
#define AUDIO_IF_BASE_ADDRESS           ST5517_AUDIO_IF_BASE_ADDRESS
#endif

/* Interrupt number (decoder) */
#ifndef AUDIO_INTERRUPT
#define AUDIO_INTERRUPT                 ST5517_AUDIO_INTERRUPT
#endif

/* CACHE ------------------------------------------------------------------- */

#ifndef CACHE_BASE_ADDRESS
#define CACHE_BASE_ADDRESS              ST5517_CACHE_BASE_ADDRESS
#endif

#ifndef ICACHE_BASE_ADDRESS
#define ICACHE_BASE_ADDRESS             ST5517_ICACHE_BASE_ADDRESS
#endif
    
#ifndef DCACHE_BASE_ADDRESS
#define DCACHE_BASE_ADDRESS             ST5517_DCACHE_BASE_ADDRESS
#endif

/* CLOCK GENERATOR---------------------------------------------------------- */

#ifndef CKG_BASE_ADDRESS
#define CKG_BASE_ADDRESS                ST5517_CKG_BASE_ADDRESS
#endif

#ifndef CFG_BASE_ADDRESS
#define CFG_BASE_ADDRESS                ST5517_CFG_BASE_ADDRESS
#endif

/* DCU --------------------------------------------------------------------- */

#ifndef DCU_BASE_ADDRESS
#define DCU_BASE_ADDRESS                ST5517_DCU_BASE_ADDRESS
#endif

/* DENC -------------------------------------------------------------------- */

/* Base address */
#ifndef DENC_BASE_ADDRESS
#define DENC_BASE_ADDRESS               ST5517_DENC_BASE_ADDRESS
#endif

/* EMI --------------------------------------------------------------------- */

#ifndef EMI_BASE_ADDRESS
#define EMI_BASE_ADDRESS                ST5517_EMI_BASE_ADDRESS
#endif

/* IRB --------------------------------------------------------------------- */

#ifndef IRB_BASE_ADDRESS
#define IRB_BASE_ADDRESS                ST5517_IRB_BASE_ADDRESS
#endif

#ifndef IRB_INTERRUPT
#define IRB_INTERRUPT                   ST5517_IRB_INTERRUPT
#endif

#ifndef IR_WAKEUP_INTERRUPT
#define IR_WAKEUP_INTERRUPT             ST5517_IR_WAKEUP_INTERRUPT
#endif

/* LLI --------------------------------------------------------------------- */

/* Base address */
#ifndef LLI_BASE_ADDRESS
#define LLI_BASE_ADDRESS                ST5517_LLI_BASE_ADDRESS
#endif

/* LOW POWER AND WATCHDOG -------------------------------------------------- */

#ifndef LPC_BASE_ADDRESS
#define LPC_BASE_ADDRESS                ST5517_LPC_BASE_ADDRESS
#endif

/* PIO --------------------------------------------------------------------- */

/* Base addresses */
#ifndef PIO_0_BASE_ADDRESS
#define PIO_0_BASE_ADDRESS              ST5517_PIO0_BASE_ADDRESS
#endif
#ifndef PIO_1_BASE_ADDRESS
#define PIO_1_BASE_ADDRESS              ST5517_PIO1_BASE_ADDRESS
#endif
#ifndef PIO_2_BASE_ADDRESS
#define PIO_2_BASE_ADDRESS              ST5517_PIO2_BASE_ADDRESS
#endif
#ifndef PIO_3_BASE_ADDRESS
#define PIO_3_BASE_ADDRESS              ST5517_PIO3_BASE_ADDRESS
#endif
#ifndef PIO_4_BASE_ADDRESS
#define PIO_4_BASE_ADDRESS              ST5517_PIO4_BASE_ADDRESS
#endif

#ifndef PIO_5_BASE_ADDRESS
#define PIO_5_BASE_ADDRESS              ST5517_PIO5_BASE_ADDRESS
#endif

/* Interrupt numbers */
#ifndef PIO_0_INTERRUPT
#define PIO_0_INTERRUPT                 ST5517_PIO0_INTERRUPT
#endif
#ifndef PIO_1_INTERRUPT
#define PIO_1_INTERRUPT                 ST5517_PIO1_INTERRUPT
#endif
#ifndef PIO_2_INTERRUPT
#define PIO_2_INTERRUPT                 ST5517_PIO2_INTERRUPT
#endif
#ifndef PIO_3_INTERRUPT
#define PIO_3_INTERRUPT                 ST5517_PIO3_INTERRUPT
#endif
#ifndef PIO_4_INTERRUPT
#define PIO_4_INTERRUPT                 ST5517_PIO4_INTERRUPT
#endif
#ifndef PIO_5_INTERRUPT
#define PIO_5_INTERRUPT                 ST5517_PIO5_INTERRUPT
#endif

/* PTI --------------------------------------------------------------------- */

/* Base address */
#ifndef PTI_BASE_ADDRESS
#define PTI_BASE_ADDRESS                ST5517_PTI_BASE_ADDRESS
#endif

/* Compressed data FIFO addresses */
#ifndef VIDEO_CD_FIFO
#define VIDEO_CD_FIFO                   ST5517_VIDEO_CD_FIFO_BASE_ADDRESS
#endif

#ifndef AUDIO_CD_FIFO
#define AUDIO_CD_FIFO                   ST5517_AUDIO_CD_FIFO_BASE_ADDRESS
#endif

#ifndef SUBPICTURE_CD_FIFO
#define SUBPICTURE_CD_FIFO              ST5517_SUBP_CD_FIFO_BASE_ADDRESS
#endif

/* Interrupt number */
#ifndef PTI_INTERRUPT
#define PTI_INTERRUPT                   ST5517_PTI_INTERRUPT
#endif

/* PWM --------------------------------------------------------------------- */

/* Base addresses */
#ifndef PWM_BASE_ADDRESS
#define PWM_BASE_ADDRESS                ST5517_PWM_BASE_ADDRESS
#endif
#ifndef STCOUNT_CONTROLLER_BASE
#define STCOUNT_CONTROLLER_BASE         ST5517_COUNTER_BASE_ADDRESS
#endif

/* Interrupt number */
#ifndef PWM_CAPTURE_INTERRUPT
#define PWM_CAPTURE_INTERRUPT           ST5517_PWM_INTERRUPT
#endif

/* SMART ------------------------------------------------------------------- */

/* Base addresses */
#ifndef SMARTCARD0_BASE_ADDRESS
#define SMARTCARD0_BASE_ADDRESS         ST5517_SC0_BASE_ADDRESS
#endif
#ifndef SMARTCARD1_BASE_ADDRESS
#define SMARTCARD1_BASE_ADDRESS         ST5517_SC1_BASE_ADDRESS
#endif

/* SSC (I2C) --------------------------------------------------------------- */

/* Base addresses */
#ifndef SSC_0_BASE_ADDRESS
#define SSC_0_BASE_ADDRESS              ST5517_SSC0_BASE_ADDRESS
#endif
#ifndef SSC_1_BASE_ADDRESS
#define SSC_1_BASE_ADDRESS              ST5517_SSC1_BASE_ADDRESS
#endif

/* Interrupt numbers */
#ifndef SSC_0_INTERRUPT
#define SSC_0_INTERRUPT                 ST5517_SSC0_INTERRUPT
#endif
#ifndef SSC_1_INTERRUPT
#define SSC_1_INTERRUPT                 ST5517_SSC1_INTERRUPT
#endif

/* SUB PICTURE ------------------------------------------------------------- */

#ifndef SUBPICTURE_BASE_ADDRESS
#define SUBPICTURE_BASE_ADDRESS         ST5517_SUBP_BASE_ADDRESS
#endif

/* TSMUX ------------------------------------------------------------------- */

/* Base address */
#ifndef TSMUX_BASE_ADDRESS
#define TSMUX_BASE_ADDRESS              ST5517_TSMUX_BASE_ADDRESS
#endif

/* TTX --------------------------------------------------------------------- */

/* TTX base address */
#ifndef TTXT_BASE_ADDRESS
#define TTXT_BASE_ADDRESS               ST5517_TTX_BASE_ADDRESS
#endif

/* TTX interrupt number */
#ifndef TELETEXT_INTERRUPT
#define TELETEXT_INTERRUPT              ST5517_TTX_INTERRUPT
#endif

/* PCP (Lite) -------------------------------------------------------------- */

/* PCPL base address */
#ifndef PCPL_BASE_ADDRESS
#define PCPL_BASE_ADDRESS               ST5517_PCPL_BASE_ADDRESS
#endif

/* PCPL interrupt number */
#ifndef PCPL_INTERRUPT
#define PCPL_INTERRUPT                  ST5517_PCPL_INTERRUPT
#endif

/* VIDEO ------------------------------------------------------------------- */

/* Base address */
#ifndef VIDEO_BASE_ADDRESS
#define VIDEO_BASE_ADDRESS              ST5517_VIDEO_BASE_ADDRESS
#endif

/* Interrupt number */
#ifndef VIDEO_INTERRUPT
#define VIDEO_INTERRUPT                 ST5517_VIDEO_INTERRUPT
#endif

/* FDMA -------------------------------------------------------------------- */

/* FDMA base address */
#ifndef FDMA_BASE_ADDRESS
#define FDMA_BASE_ADDRESS               ST5517_FDMA_BASE_ADDRESS
#endif

/* FDMA interrupt number */
#ifndef FDMA_INTERRUPT
#define FDMA_INTERRUPT                  ST5517_FDMA_INTERRUPT
#endif

#endif /* GENERIC_ADDRESSES */
    
#ifdef __cplusplus
}
#endif

#endif /* __STI5517_H */
