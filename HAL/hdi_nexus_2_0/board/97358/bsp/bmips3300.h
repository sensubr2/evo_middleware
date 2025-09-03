/***************************************************************************
 *     Copyright (c) 2009-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: bmips3300.h $
 * $brcm_Revision: Hydra_Software_Devel/1 $
 * $brcm_Date: 4/28/11 1:38p $
 *
 * Author: Kaushik Bhattacharyya
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /rockford/bsp/bcm97358/no-os/src/sde/bmips3300.h $
 * 
 * Hydra_Software_Devel/1   4/28/11 1:38p jkim
 * SWCFE-507: Initial file
 * 
 * Bsp_Software_Devel/3   10/1/09 1:56p farshidf
 * SW7550-38: define fix
 * 
 * Bsp_Software_Devel/1   7/7/09 1:15p kaushikb
 * PR56608: Adding to src cntrl.
 *

***************************************************************************/

#ifndef __BMIPS_3300_H__
#define __BMIPS_3300_H__

#include    "bmips.h"


#if defined(__ASSEMBLER__)
#define CP0_INDEX            $0
#define CP0_RANDOM            $1
#define CP0_ENTRY_LO_0        $2
#define CP0_ENTRY_LO_1        $3
#define CP0_CONTEXT            $4
#define    CP0_PAGE_MASK        $5
#define CP0_WIRED            $6
#define CP0_BAD_VADDR        $8
#define CP0_COUNT            $9
#define CP0_ENTRY_HI        $10
#define CP0_COMPARE            $11
#define CP0_STATUS            $12
#define CP0_CAUSE            $13
#define CP0_EPC                $14
#define CPO_PROC_ID            $15
#define CP0_CONFIG            $16
#define CP0_CONFIG1            $16,1
#define CP0_LLADDR            $17
#define CP0_BRCM_CONFIG0    $22
#define CP0_BRCM_PLL        $22,4
#define CP0_BRCM_CONFIG1    $22,5
#define CP0_CORE_BASE        $22,6
#define CP0_DEBUG            $23
#define CP0_DEBUG_EPC        $24
#define CP0_TAG_LO            $28
#define CP0_DATA_LO            $28,1
#define CP0_ERROR_EPC        $30
#define CP0_DE_SAVE            $31
#endif

#define        CP0_INDEX_Index_MASK                        _MM_MAKEMASK(5,0)
#define        CCP0_INDEX_Index_SHIFT                        (0)

#define        CP0_RANDOM_P_MASK                            _MM_MAKEMASK1(31)
#define        CP0_RANDOM_P_SHIFT                            (31)

#define        CP0_RANDOM_RANDOM_MASK                        _MM_MAKEMASK(5,0)
#define        CP0_RANDOM_RANDOM_SHIFT                        (0)

#define        CP0_ENTRY_LO_0_G_MASK                        _MM_MAKEMASK1(0)
#define        CP0_ENTRY_LO_0_G_SHIFT                         (0)

#define        CP0_ENTRY_LO_0_V_MASK                        _MM_MAKEMASK1(1)
#define        CP0_ENTRY_LO_0_V_SHIFT                         (1)

#define        CP0_ENTRY_LO_0_D_MASK                        _MM_MAKEMASK1(2)
#define        CP0_ENTRY_LO_0_D_SHIFT                         (2)

#define        CP0_ENTRY_LO_0_CA_MASK                        _MM_MAKEMASK(3,3)
#define        CP0_ENTRY_LO_0_CA_SHIFT                         (3)

#define        CP0_ENTRY_LO_0_PFN_MASK                        _MM_MAKEMASK(20,6)
#define        CP0_ENTRY_LO_0_PFN_SHIFT                     (6)

#define        CP0_ENTRY_LO_1_G_MASK                        _MM_MAKEMASK1(0)
#define        CP0_ENTRY_LO_1_G_SHIFT                         (0)

#define        CP0_ENTRY_LO_1_V_MASK                        _MM_MAKEMASK1(1)
#define        CP0_ENTRY_LO_1_V_SHIFT                         (1)

#define        CP0_ENTRY_LO_1_D_MASK                        _MM_MAKEMASK1(2)
#define        CP0_ENTRY_LO_1_D_SHIFT                         (2)

#define        CP0_ENTRY_LO_1_CA_MASK                        _MM_MAKEMASK(3,3)
#define        CP0_ENTRY_LO_1_CA_SHIFT                         (3)

#define        CP0_ENTRY_LO_1_PFN_MASK                        _MM_MAKEMASK(20,6)
#define        CP0_ENTRY_LO_1_PFN_SHIFT                     (6)

#define        CP0_CONTEXT_BadVPN2_MASK                     _MM_MAKEMASK(19,4)
#define        CP0_CONTEXT_BadVPN2_SHIFT                     (4)

#define        CP0_CONTEXT_PTEBASE_MASK                    _MM_MAKEMASK(9,23)
#define        CP0_CONTEXT_PTEBASE_SHIFT                      (23)

#define        CP0_PAGE_MASK_MASK_MASK                        _MM_MAKEMASK(16,13)
#define        CP0_PAGE_MASK_MASK_SHIFT                     (13)

#define        CP0_WIRED_WIRED_MASK                        _MM_MAKEMASK(5,0)
#define        CP0_WIRED_WIRED_SHIFT                         (0)

#define        CP0_BAD_VADDR_BadVAddr_MASK                    _MM_MAKEMASK(32,0)
#define        CP0_BAD_VADDR_BadVAddr_SHIFT                 (0)

#define        CP0_COUNT_COUNT_MASK                        _MM_MAKEMASK(32,0)
#define        CP0_COUNT_COUNT_SHIFT                         (0)

#define        CP0_ENTRY_HI_ASID_MASK                        _MM_MAKEMASK(8,0)
#define        CP0_ENTRY_HI_ASID_SHIFT                         (0)

#define        CP0_ENTRY_HI_VPN2_MASK                        _MM_MAKEMASK(19,13)
#define        CP0_ENTRY_HI_VPN2_SHIFT                        (13)

#define        CP0_COMPARE_COMPARE_MASK                    _MM_MAKEMASK(32,0)
#define        CP0_COMPARE_COMPARE_SHIFT                    (0)

#define        CP0_STATUS_CU0_MASK                            _MM_MAKEMASK1(28)
#define        CP0_STATUS_CU0_SHIFT                          (28)

#define        CP0_STATUS_CU1_MASK                            _MM_MAKEMASK1(29)
#define        CP0_STATUS_CU1_SHIFT                         (28)

#define        CP0_STATUS_CU2_MASK                            _MM_MAKEMASK1(30)
#define        CP0_STATUS_CU2_SHIFT                          (28)

#define        CP0_STATUS_CU3_MASK                            _MM_MAKEMASK1(31)
#define        CP0_STATUS_CU3_SHIFT                        (28)

#define        CP0_STATUS_FR_MASK                            _MM_MAKEMASK1(26)
#define        CP0_STATUS_FR_SHIFT                            (26)

#define        CP0_STATUS_RE_MASK                            _MM_MAKEMASK1(25)
#define        CP0_STATUS_RE_SHIFT                            (25)

#define        CP0_STATUS_BEV_MASK                            _MM_MAKEMASK1(22)
#define        CP0_STATUS_BEV_SHIFT                        (22)

#define        CP0_STATUS_TS_MASK                            _MM_MAKEMASK1(21)
#define        CP0_STATUS_TS_SHIFT                             (21)

#define        CP0_STATUS_SR_MASK                            _MM_MAKEMASK1(20)
#define        CP0_STATUS_SR_SHIFT                            (20)

#define        CP0_STATUS_NMI_MASK                            _MM_MAKEMASK1(19)
#define        CP0_STATUS_NMI_SHIFT                         (19)

#define        CP0_STATUS_IM_MASK                            _MM_MAKEMASK(8,8)
#define        CP0_STATUS_IM_SHIFT                            (8)

#define        CP0_STATUS_KSU_MASK                            _MM_MAKEMASK(2,3)
#define        CP0_STATUS_KSU_SHIFT                        (3)

#define        CP0_STATUS_ERL_MASK                            _MM_MAKEMASK1(2)
#define        CP0_STATUS_ERL_SHIFT                        (2)

#define        CP0_STATUS_EXL_MASK                            _MM_MAKEMASK1(1)
#define        CP0_STATUS_EXL_SHIFT                        (1)

#define        CP0_STATUS_IE_MASK                            _MM_MAKEMASK1(0)
#define        CP0_STATUS_IE_SHIFT                             (0)

#define        CP0_CAUSE_BD_MASK                            _MM_MAKEMASK1(31)
#define        CP0_CAUSE_BD_SHIFT                             (31)

#define        CP0_CAUSE_CE_MASK                            _MM_MAKEMASK(2,28)
#define        CP0_CAUSE_CE_SHIFT                            (28)

#define        CP0_CAUSE_IV_MASK                            _MM_MAKEMASK1(23)
#define        CP0_CAUSE_IV_SHIFT                            (23)

#define        CP0_CAUSE_IP_MASK                            _MM_MAKEMASK(6,10)
#define        CP0_CAUSE_IP_SHIFT                             (10)

#define        CP0_CAUSE_SW_MASK                            _MM_MAKEMASK(2,8)
#define        CP0_CAUSE_SW_SHIFT                             (8)

#define        CP0_CAUSE_EXCCODE_MASK                        _MM_MAKEMASK(5,2)
#define        CP0_CAUSE_EXCCODE_SHIFT                          (2)

#define        CP0_EPC_EPC_MASK                            _MM_MAKEMASK(32,0)
#define        CP0_EPC_EPC_SHIFT                              (0)

#define        CPO_PROC_ID_COMPANYOPTIONS_MASK                _MM_MAKEMASK(8,24)
#define        CPO_PROC_ID_COMPANYOPTIONS_SHIFT             (24)

#define        CPO_PROC_ID_COMPANYID_MASK                    _MM_MAKEMASK(8,16)
#define        CPO_PROC_ID_COMPANYID_SHIFT                     (16)

#define        CPO_PROC_ID_PROCESSORID_MASK                _MM_MAKEMASK(8,8)
#define        CPO_PROC_ID_PROCESSORID_SHIFT                 (8)

#define        CPO_PROC_ID_REVISION_MASK                    _MM_MAKEMASK(8,0)
#define        CPO_PROC_ID_REVISION_SHIFT                     (0)

#define        CP0_CONFIG_M_MASK                            _MM_MAKEMASK1(31)
#define        CP0_CONFIG_M_SHIFT                             (31)

#define        CP0_CONFIG_U_MASK                            _MM_MAKEMASK(15,16)
#define        CP0_CONFIG_U_SHIFT                             (16)

#define        CP0_CONFIG_BE_MASK                            _MM_MAKEMASK1(15)
#define        CP0_CONFIG_BE_SHIFT                             (15)

#define        CP0_CONFIG_AT_MASK                            _MM_MAKEMASK(2,13)
#define        CP0_CONFIG_AT_SHIFT                             (13)

#define        CP0_CONFIG_AR_MASK                            _MM_MAKEMASK(3,10)
#define        CP0_CONFIG_AR_SHIFT                             (10)

#define        CP0_CONFIG_MT_MASK                            _MM_MAKEMASK(3,7)
#define        CP0_CONFIG_MT_SHIFT                             (7)

#define        CP0_CONFIG_K0_MASK                            _MM_MAKEMASK(3,0)
#define        CP0_CONFIG_K0_SHIFT                             (0)

#define        CP0_CONFIG1_M_MASK                            _MM_MAKEMASK1(31)
#define        CP0_CONFIG1_M_SHIFT                             (31)

#define        CP0_CONFIG1_MSZ_MASK                        _MM_MAKEMASK(6,25)
#define        CP0_CONFIG1_MSZ_SHIFT                         (25)

#define        CP0_CONFIG1_IS_MASK                            _MM_MAKEMASK(3,22)
#define        CP0_CONFIG1_IS_SHIFT                         (22)

#define        CP0_CONFIG1_IL_MASK                            _MM_MAKEMASK(3,19)
#define        CP0_CONFIG1_IL_SHIFT                         (19)

#define        CP0_CONFIG1_IA_MASK                            _MM_MAKEMASK(3,16)
#define        CP0_CONFIG1_IA_SHIFT                         (16)

#define        CP0_CONFIG1_DS_MASK                            _MM_MAKEMASK(3,13)
#define        CP0_CONFIG1_DS_SHIFT                         (13)

#define        CP0_CONFIG1_DL_MASK                            _MM_MAKEMASK(3,10)
#define        CP0_CONFIG1_DL_SHIFT                        (10)

#define        CP0_CONFIG1_DA_MASK                            _MM_MAKEMASK(3,7)
#define        CP0_CONFIG1_DA_SHIFT                         (7)

#define        CP0_CONFIG1_C2_MASK                            _MM_MAKEMASK1(6)
#define        CP0_CONFIG1_C2_SHIFT                         (6)

#define        CP0_CONFIG1_MD_MASK                            _MM_MAKEMASK1(5)
#define        CP0_CONFIG1_MD_SHIFT                         (5)

#define        CP0_CONFIG1_WR_MASK                            _MM_MAKEMASK1(3)
#define        CP0_CONFIG1_WR_SHIFT                         (3)

#define        CP0_CONFIG1_CA_MASK                            _MM_MAKEMASK1(2)
#define        CP0_CONFIG1_CA_SHIFT                         (2)

#define        CP0_CONFIG1_EP_MASK                            _MM_MAKEMASK1(1)
#define        CP0_CONFIG1_EP_SHIFT                         (1)

#define        CP0_CONFIG1_FP_MASK                            _MM_MAKEMASK1(0)
#define        CP0_CONFIG1_FP_SHIFT                         (0)

#define        CP0_LLADDR_PADDR_MASK                        _MM_MAKEMASK(28,0)
#define        CP0_LLADDR_PADDR_SHIFT                        (0)

#define        CP0_BRCM_CONFIG0_ICE_MASK                    _MM_MAKEMASK1(31)
#define        CP0_BRCM_CONFIG0_ICE_SHIFT                     (31)

#define        CP0_BRCM_CONFIG0_DCE_MASK                    _MM_MAKEMASK1(30)
#define        CP0_BRCM_CONFIG0_DCE_SHIFT                     (30)

#define        CP0_BRCM_CONFIG0_RAC_MASK                    _MM_MAKEMASK1(29)
#define        CP0_BRCM_CONFIG0_RAC_SHIFT                     (29)

#define        CP0_BRCM_CONFIG0_TLBPD_MASK                    _MM_MAKEMASK1(28)
#define        CP0_BRCM_CONFIG0_TLBPD_SHIFT                  (28)

#define        CP0_BRCM_CONFIG0_EJTGPD_MASK                _MM_MAKEMASK1(27)
#define        CP0_BRCM_CONFIG0_EJTGPD_SHIFT                 (27)

#define        CP0_BRCM_CONFIG0_DSUP_MASK                    _MM_MAKEMASK1(25)
#define        CP0_BRCM_CONFIG0_DSUP_SHIFT                     (25)

#define        CP0_BRCM_CONFIG0_DCP_MASK                    _MM_MAKEMASK1(24)
#define        CP0_BRCM_CONFIG0_DCP_SHIFT                     (24)

#define        CP0_BRCM_CONFIG0_ASDL_MASK                    _MM_MAKEMASK1(22)
#define        CP0_BRCM_CONFIG0_ASDL_SHIFT                     (22)

#define        CP0_BRCM_CONFIG0_CLF_MASK                    _MM_MAKEMASK1(20)
#define        CP0_BRCM_CONFIG0_CLF_SHIFT                     (20)

#define        CP0_BRCM_CONFIG0_CNTD_MASK                    _MM_MAKEMASK1(0)
#define        CP0_BRCM_CONFIG0_CNTD_SHIFT                     (0)

#define        CP0_BRCM_PLL_ASC_MASK                        _MM_MAKEMASK1(22)
#define        CP0_BRCM_PLL_ASC_SHIFT                         (22)

#define        CP0_BRCM_PLL_ASCR_MASK                        _MM_MAKEMASK(2,23)
#define        CP0_BRCM_PLL_ASCR_SHIFT                         (23)

#define        CP0_BRCM_CONFIG1_BHTD_MASK                    _MM_MAKEMASK1(16)
#define        CP0_BRCM_CONFIG1_BHTD_SHIFT                     (16)

#define        CP0_CORE_BASE_CBA_MASK                        _MM_MAKEMASK(14,18)
#define        CP0_CORE_BASE_CBA_SHIFT                         (18)

#define        CP0_CORE_BASE_MSK_MASK                        _MM_MAKEMASK(4,2)
#define        CP0_CORE_BASE_MSK_SHIFT                         (2)

#define        CP0_DEBUG_DBD_MASK                            _MM_MAKEMASK1(31)
#define        CP0_DEBUG_DBD_SHIFT                            (31)

#define        CP0_DEBUG_DM_MASK                            _MM_MAKEMASK1(30)
#define        CP0_DEBUG_DM_SHIFT                            (30)

#define        CP0_DEBUG_NIS_MASK                            _MM_MAKEMASK1(14)
#define        CP0_DEBUG_NIS_SHIFT                            (14)

#define        CP0_DEBUG_UMS_MASK                            _MM_MAKEMASK1(13)
#define        CP0_DEBUG_UMS_SHIFT                            (13)

#define        CP0_DEBUG_OES_MASK                            _MM_MAKEMASK1(12)
#define        CP0_DEBUG_OES_SHIFT                            (12)

#define        CP0_DEBUG_TLF_MASK                            _MM_MAKEMASK1(11)
#define        CP0_DEBUG_TLF_SHIFT                             (11)

#define        CP0_DEBUG_BsF_MASK                            _MM_MAKEMASK1(10)
#define        CP0_DEBUG_BsF_SHIFT                             (10)

#define        CP0_DEBUG_SSt_MASK                            _MM_MAKEMASK1(8)
#define        CP0_DEBUG_SSt_SHIFT                             (8)

#define        CP0_DEBUG_Jtag_Rst_MASK                        _MM_MAKEMASK1(7)
#define        CP0_DEBUG_Jtag_Rst_SHIFT                     (7)

#define        CP0_DEBUG_DINT_MASK                            _MM_MAKEMASK1(5)
#define        CP0_DEBUG_DINT_SHIFT                         (5)

#define        CP0_DEBUG_DIB_MASK                            _MM_MAKEMASK1(4)
#define        CP0_DEBUG_DIB_SHIFT                                (4)

#define        CP0_DEBUG_DDBS_MASK                            _MM_MAKEMASK1(3)
#define        CP0_DEBUG_DDBS_SHIFT                            (3)

#define        CP0_DEBUG_DDBS_MASK                            _MM_MAKEMASK1(3)
#define        CP0_DEBUG_DDBS_SHIFT                            (3)

#define        CP0_DEBUG_DDBL_MASK                            _MM_MAKEMASK1(2)
#define        CP0_DEBUG_DDBL_SHIFT                            (2)

#define        CP0_DEBUG_DBp_MASK                            _MM_MAKEMASK1(1)
#define        CP0_DEBUG_DBp_SHIFT                                (1)

#define        CP0_DEBUG_DSS_MASK                            _MM_MAKEMASK1(0)
#define        CP0_DEBUG_DSS_SHIFT                             (0)

#define        CP0_DEBUG_EPC_DEPC_MASK                        _MM_MAKEMASK(32,0)
#define        CP0_DEBUG_EPC_DEPC_SHIFT                     (0)

#define        CP0_TAG_LO_PA_MASK                            _MM_MAKEMASK(20,12)
#define        CP0_TAG_LO_PA_SHIFT                            (12)

#define        CP0_TAG_LO_Dirty_MASK                        _MM_MAKEMASK1(7)
#define        CP0_TAG_LO_Dirty_SHIFT                         (7)

#define        CP0_TAG_LO_Valid_MASK                        _MM_MAKEMASK1(6)
#define        CP0_TAG_LO_Valid_SHIFT                         (6)

#define        CP0_TAG_LO_Lock_MASK                        _MM_MAKEMASK1(5)
#define        CP0_TAG_LO_Lock_SHIFT                         (5)

#define        CP0_DATA_LO_DATA_MASK                        _MM_MAKEMASK(32,0)
#define        CP0_DATA_LO_DATA_SHIFT                           (0)

#define        CP0_ERROR_EPC_ErrorEPC_MASK                    _MM_MAKEMASK(32,0)
#define        CP0_ERROR_EPC_ErrorEPC_SHIFT                 (0)

#define        CP0_DE_SAVE_DESAVE_MASK                        _MM_MAKEMASK(32,0)
#define        CP0_DE_SAVE_DESAVE_SHIFT                      (0)


#ifdef NEW_BSP_CFE
#define        SR_IBIT8                                    0x00008000    /* bit level 8 */
#endif


#define MISB_BRIDGE_WG_MODE_MODE_0        0x0
#define MISB_BRIDGE_WG_MODE_MODE_1        0x1<<BCHP_MISB_BRIDGE_WG_MODE_N_TIMEOUT_MODE_SHIFT
#define MISB_BRIDGE_WG_MODE_MODE_2        0x2<<BCHP_MISB_BRIDGE_WG_MODE_N_TIMEOUT_MODE_SHIFT
#define MISB_BRIDGE_WG_MODE_TIMEOUT        0xc8

#define MISB_BRIDGE_MISB_SPLIT_MODE_ENABLE 0x1
#define MISB_BRIDGE_MISB_SPLIT_MODE_DISABLE 0x0

#define BRCM_RAC_CONFIG                        0xFF400000
#define BRCM_RAC_ADDRESS_RANGE                0xFF400004

#define BRCM_RAC_CONFIG_RAC_I_MASK            (0x1<<0)
#define BRCM_RAC_CONFIG_RAC_D_MASK            (0x1<<1)
#define BRCM_RAC_CONFIG_PF_I_MASK            (0x1<<2)
#define BRCM_RAC_CONFIG_PF_D_MASK            (0x1<<3)

#endif
