/****************************************************************************
 *     Copyright (c) 2006-2011, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: pwrdn.c $
 * $brcm_Revision: 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2 $
 * $brcm_Date: 10/13/11 3:23a $
 *
 * Module Description:
 *
 * Revision History:
 * $brcm_Log: /HDI/Hdi_4/board/97358/bsp/pwrdn.c $
 * 
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   10/13/11 3:23a ksk
 * CSP463699: Fixed BSPCFG_VideoConfig correctly.
 * 
 * 97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   10/10/11 8:17p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig
 * 
 * sureshkn_97358_NDS_HDI4_M3.1/1   8/16/11 7:08p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   12/15/10 8:36p ksk
 * CSP373514: Adding Hdmi support
 * 
 * M3_NDS_HDI4/1   6/25/09 3:00p agadre
 * CSP238621: Power down unused CORES. Currently the candidates are
 * 1) Ethernet
 * 2) HDMI
 * 3) TDAC1
 * 
 ***************************************************************************/
#include "bstd.h"
#include "priv/nexus_core.h"

#include "bchp_clkgen.h"
#include "bchp_hdmi_tx_phy.h"
#include "bchp_misc.h"

#include "bspcfg.h"

BDBG_MODULE(pwrdn);

/****************************************************************************
****************************************************************************/
void BCM_PwrdnUnusedCores()
{

/* TODO - FIXIT */
#if 0 
    const BSPCFG_VideoConfig *pVideoConfig;
    uint32_t                      ulRegData;

    BSPCFG_GetVideoConfig(&pVideoConfig);
    /* Shut off ethernet */
    BDBG_WRN(("Power down Ethernet core."));
    ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_CLKGEN_PWRDN_CTRL_0);
    ulRegData |=  BCHP_CLKGEN_PWRDN_CTRL_0_PWRDN_CLOCK_216_CG_ENET_MASK;
    BREG_Write32(g_pCoreHandles->reg, BCHP_CLKGEN_PWRDN_CTRL_0, ulRegData);

    ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_CLKGEN_PWRDN_CTRL_1);
    ulRegData |=  BCHP_CLKGEN_PWRDN_CTRL_1_PWRDN_CLOCK_108_CG_ENET_MASK;
    BREG_Write32(g_pCoreHandles->reg, BCHP_CLKGEN_PWRDN_CTRL_1, ulRegData);

    ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_CLKGEN_PWRDN_CTRL_2);
    ulRegData |=  BCHP_CLKGEN_PWRDN_CTRL_2_PWRDN_CLOCK_25_CG_ENET_MASK;
    BREG_Write32(g_pCoreHandles->reg, BCHP_CLKGEN_PWRDN_CTRL_2, ulRegData);

    if(!pVideoConfig->bHasHdmiOutput)
    {
    /* Shut of HDMI */
        BDBG_WRN(("Power down HDMI core."));
        ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL);
        ulRegData |= BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_0_PWRDN_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_1_PWRDN_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_2_PWRDN_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_CK_PWRDN_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_PLL_PWRDN_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_REF_COMP_PWRDN_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_PWRDN_BG_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_0_RESET_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_1_RESET_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_2_RESET_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_TX_CK_RESET_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_A_RESET_MASK |
                                 BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL_D_RESET_MASK;
        BREG_Write32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_RESET_CTL, ulRegData);

        ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_0);
        ulRegData |= BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_0_RND_PWRDN_MASK;
        BREG_Write32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_0, ulRegData);

        ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_1);
        ulRegData |= BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_1_I_PWR_DN_CH1_MASK;
        BREG_Write32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_1, ulRegData);

        ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_2);
        ulRegData |= BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_2_I_PWRDN_CH2_MASK;
        BREG_Write32(g_pCoreHandles->reg, BCHP_HDMI_TX_PHY_HDMI_TX_PHY_CTL_2, ulRegData);
    }

    /* Power doen TDAC1 */
    BDBG_WRN(("Power down TDAC1."));
    ulRegData = BREG_Read32(g_pCoreHandles->reg, BCHP_MISC_TDAC1_BG_CTRL_REG);
    ulRegData &= ~(BCHP_MISC_TDAC1_BG_CTRL_REG_PWRDN_REFAMP_MASK |
                             BCHP_MISC_TDAC1_BG_CTRL_REG_PWRDN_MASK);
    BREG_Write32(g_pCoreHandles->reg, BCHP_MISC_TDAC1_BG_CTRL_REG, ulRegData);
#endif    
}
