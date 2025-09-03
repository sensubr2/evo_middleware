/***************************************************************************
 *     Copyright (c) 2006-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: int1.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1 $
 * $brcm_Date: 8/18/11 6:44p $
 *
 * Module Description:
 *   CPU and External Level 1 Interrupt Handler 
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/board/common/bsp/int1.c $
 * 
 * NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:44p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * cnovak_NDS_HDI4_M3/6   9/19/08 1:03p cnovak
 * CSP174702: Remove legacy functions
 * 
 * cnovak_NDS_HDI4_M3/5   8/15/08 11:07a cnovak
 * CSP174702: Porting to Nexus.
 * 
 ***************************************************************************/

#include "ucos.h"    /* OSEnter/ExitCriticalSection */

#include "bstd.h"
#include "bchp_hif_cpu_intr1.h"
#include "int1.h"

BDBG_MODULE(int1);

/****************************************************************************
    Local #define's
****************************************************************************/
#define INT1_GET_REG_NUM(id)    (((id)&0xe0) >> 5)
#define INT1_GET_BIT_NUM(id)    ((id)&0x1f)

#if (BCHP_CHIP == 7401)
#define INT1_MAX_L1_INTERRUPTS  (64)
#elif (BCHP_CHIP == 7325)
#define INT1_MAX_L1_INTERRUPTS  (70)
#elif (BCHP_CHIP == 7358)
#define INT1_MAX_L1_INTERRUPTS  (96)
#endif

/****************************************************************************
    Local data structures
****************************************************************************/
typedef struct
{
    FN_L1_ISR isr;
    void      *pParam1;
    int       iParam2;
} Int1Vector;

/****************************************************************************
    Static variables
****************************************************************************/
static BREG_Handle ghReg = NULL;
static Int1Vector Int1L1VectorTable[INT1_MAX_L1_INTERRUPTS];

/****************************************************************************
****************************************************************************/
void
INT1_Init(BREG_Handle hReg)
{
    BDBG_ASSERT(hReg != NULL);
    
    ghReg = hReg;
}

/****************************************************************************
    void INT1_Isr()

    Main interrupt handler: Handle all CPU L1 interrupts
****************************************************************************/
void 
INT1_Isr(void)
{
    unsigned i;
    Int1Vector *vec;
    uint32_t IntrStatus;
    uint32_t IntrMaskStatus;

    /* Handle int register 0 first */
    IntrStatus = BREG_Read32_isr(ghReg, BCHP_HIF_CPU_INTR1_INTR_W0_STATUS);
    /* Invert the mask status. We're interested in cleared mask bits */
    IntrMaskStatus = ~(BREG_Read32_isr(ghReg, BCHP_HIF_CPU_INTR1_INTR_W0_MASK_STATUS));

    if ((IntrStatus & IntrMaskStatus))
    {
        IntrStatus &= IntrMaskStatus;

        for (i = 0; i < 32; i++) {
            if (IntrStatus & 0x1) {
                vec = &(Int1L1VectorTable[i]);
                if (vec->isr != 0) {
                    vec->isr(vec->pParam1, vec->iParam2);
                }
            }
            IntrStatus >>= 1; 
        }
    }

    IntrStatus = BREG_Read32_isr(ghReg, BCHP_HIF_CPU_INTR1_INTR_W1_STATUS);
    /* Invert the mask status. We're interested in cleared mask bits */
    IntrMaskStatus = ~(BREG_Read32_isr(ghReg, BCHP_HIF_CPU_INTR1_INTR_W1_MASK_STATUS));
    if ((IntrStatus & IntrMaskStatus))
    {
        IntrStatus &= IntrMaskStatus;

        for (i = 32; i < 64; i++) {
            if (IntrStatus & 0x1) {
                vec = &(Int1L1VectorTable[i]);
                if (vec->isr != 0) {
                    vec->isr(vec->pParam1, vec->iParam2);
                }
            } 
            IntrStatus >>= 1; 
        }
    }

#if (BCHP_CHIP == 7325)||(BCHP_CHIP == 7358)
    IntrStatus = BREG_Read32_isr(ghReg, BCHP_HIF_CPU_INTR1_INTR_W2_STATUS);
    /* Invert the mask status. We're interested in cleared mask bits */
    IntrMaskStatus = ~(BREG_Read32_isr(ghReg, BCHP_HIF_CPU_INTR1_INTR_W2_MASK_STATUS));
    if ((IntrStatus & IntrMaskStatus))
    {
        IntrStatus &= IntrMaskStatus;

        for (i = 64; i < INT1_MAX_L1_INTERRUPTS; i++) {
            if (IntrStatus & 0x1) {
                vec = &(Int1L1VectorTable[i]);
                if (vec->isr != 0) {
                    vec->isr(vec->pParam1, vec->iParam2);
                }
            } 
            IntrStatus >>= 1; 
        }
    }
#endif
}

/****************************************************************************
****************************************************************************/
BERR_Code
INT1_DisableIsr(unsigned intId)
{
    uint32_t reg_num = INT1_GET_REG_NUM(intId);
    uint32_t bit_num = INT1_GET_BIT_NUM(intId);
    uint32_t intBit = 0x1 << bit_num;
    uint32_t maskRegister;

    if (intId >= INT1_MAX_L1_INTERRUPTS) {
        return BERR_INVALID_PARAMETER;
    }

    switch (reg_num) {
        case 0:
            maskRegister = BCHP_HIF_CPU_INTR1_INTR_W0_MASK_SET;
            break;
        case 1:
            maskRegister = BCHP_HIF_CPU_INTR1_INTR_W1_MASK_SET;
            break;
        case 2:
            maskRegister = BCHP_HIF_CPU_INTR1_INTR_W2_MASK_SET;
            break;
        default:
            /* Shouldn't get here. We already range checked intId */
            return BERR_INVALID_PARAMETER;
    }

    OSEnterCritical();
    BREG_Write32_isr(ghReg, maskRegister, intBit);
    OSExitCritical();
    
    return BERR_SUCCESS;
}

/****************************************************************************
****************************************************************************/
BERR_Code
INT1_EnableIsr(unsigned intId)
{
    uint32_t reg_num = INT1_GET_REG_NUM(intId);
    uint32_t bit_num = INT1_GET_BIT_NUM(intId);
    uint32_t intBit = 0x1 << bit_num;
    uint32_t maskRegister;

    if (intId >= INT1_MAX_L1_INTERRUPTS) {
        return BERR_INVALID_PARAMETER;
    }

    switch (reg_num) {
        case 0:
            maskRegister = BCHP_HIF_CPU_INTR1_INTR_W0_MASK_CLEAR;
            break;
        case 1:
            maskRegister = BCHP_HIF_CPU_INTR1_INTR_W1_MASK_CLEAR;
            break;
        case 2:
            maskRegister = BCHP_HIF_CPU_INTR1_INTR_W2_MASK_CLEAR;
            break;
        default:
            /* Shouldn't get here. We already range checked intId */
            return BERR_INVALID_PARAMETER;
    }

    OSEnterCritical();
    BREG_Write32_isr(ghReg, maskRegister, intBit);
    OSExitCritical();

    return BERR_SUCCESS;
}

/****************************************************************************
****************************************************************************/
BERR_Code
INT1_ConnectIsr(unsigned intId, FN_L1_ISR pFunc, void *pParam1, int iParam2)
{
    if (intId >= INT1_MAX_L1_INTERRUPTS) {
        return BERR_INVALID_PARAMETER;
    }

    Int1L1VectorTable[intId].isr = pFunc;
    Int1L1VectorTable[intId].pParam1 = pParam1;
    Int1L1VectorTable[intId].iParam2 = iParam2;
   
    return BERR_SUCCESS;   
}

/****************************************************************************
****************************************************************************/
BERR_Code
INT1_RemoveIsr(unsigned intId)
{
    if (intId >= INT1_MAX_L1_INTERRUPTS) {
        return BERR_INVALID_PARAMETER;
    }

    Int1L1VectorTable[intId].isr = NULL;
    Int1L1VectorTable[intId].pParam1 = NULL;
    Int1L1VectorTable[intId].iParam2 = 0;

    return BERR_SUCCESS;   
}

