/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_intr.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2011-04-27
* Description:  SM1670 HAL trace types header
* History:
*               Jollen 2011-04-27  v1.0 created
*******************************************************************************/

#ifndef __HAL_INTR_H
#define __HAL_INTR_H

#ifdef __cplusplus
extern "C"{
#endif


//module interrupt request vector
#define IRQ_SHIFT   1
enum
{
    IRQ_VCT_EXTIN0    = (0 + IRQ_SHIFT),
    IRQ_VCT_EXTIN1    = (1 + IRQ_SHIFT),
    IRQ_VCT_SCTRL     = (2 + IRQ_SHIFT),
    IRQ_VCT_SDMA      = (3 + IRQ_SHIFT),
    IRQ_VCT_GDMA0     = (4 + IRQ_SHIFT),
    IRQ_VCT_GDMA1     = (5 + IRQ_SHIFT),
    IRQ_VCT_GDMA2     = (6 + IRQ_SHIFT),
    IRQ_VCT_GDMA3     = (7 + IRQ_SHIFT),
    IRQ_VCT_GDMA4     = (8 + IRQ_SHIFT),
    IRQ_VCT_GDMA5     = (9 + IRQ_SHIFT),
    IRQ_VCT_BMT       = (10 + IRQ_SHIFT),
    IRQ_VCT_MPU       = (11 + IRQ_SHIFT),
    IRQ_VCT_SHA       = (12 + IRQ_SHIFT),
    IRQ_VCT_ADES_A    = (13 + IRQ_SHIFT),
    IRQ_VCT_ADES_B    = (14 + IRQ_SHIFT),
    IRQ_VCT_KL        = (15 + IRQ_SHIFT),
    IRQ_VCT_RSA       = (16 + IRQ_SHIFT),
    IRQ_VCT_RTIC      = (17 + IRQ_SHIFT),
    IRQ_VCT_SC_0      = (18 + IRQ_SHIFT),
    IRQ_VCT_SC_1      = (19 + IRQ_SHIFT),
    IRQ_VCT_SSPM      = (20 + IRQ_SHIFT),
    IRQ_VCT_I2CM      = (21 + IRQ_SHIFT),
    IRQ_VCT_SDH       = (22 + IRQ_SHIFT),
    IRQ_VCT_SDD       = (23 + IRQ_SHIFT),
    IRQ_VCT_USB       = (24 + IRQ_SHIFT),
    IRQ_VCT_NFC       = (25 + IRQ_SHIFT),
    IRQ_VCT_TM0       = (26 + IRQ_SHIFT),
    IRQ_VCT_TM1       = (27 + IRQ_SHIFT),
    IRQ_VCT_TM2       = (28 + IRQ_SHIFT),
    IRQ_VCT_WDOG      = (29 + IRQ_SHIFT),
    IRQ_VCT_SJTAG     = (30 + IRQ_SHIFT),
    IRQ_VCT_CMI       = (31 + IRQ_SHIFT),
    IRQ_VCT_TSB       = (32 + IRQ_SHIFT),
    IRQ_VCT_TSP1_CBUF = (33 + IRQ_SHIFT),
    IRQ_VCT_TSP1_OBUF = (34 + IRQ_SHIFT),
    IRQ_VCT_RCD       = (35 + IRQ_SHIFT),
    IRQ_VCT_NSK       = (36 + IRQ_SHIFT),
    IRQ_VCT_CACHE     = (37 + IRQ_SHIFT),
    IRQ_VCT_ADES_C    = (38 + IRQ_SHIFT),
    IRQ_VCT_RNG       = (39 + IRQ_SHIFT),
    IRQ_VCT_TSB2      = (40 + IRQ_SHIFT),
    IRQ_VCT_TSP1_EBUF = (41 + IRQ_SHIFT),
    IRQ_VCT_EBI_SLV   = (42 + IRQ_SHIFT),
    IRQ_VCT_TSP2_CBUF = (43 + IRQ_SHIFT),
    IRQ_VCT_TSP2_OBUF = (44 + IRQ_SHIFT),
    IRQ_VCT_TSP2_EBUF = (45 + IRQ_SHIFT),
};


#ifdef __cplusplus
}
#endif

#endif // __HAL_INTR_H
