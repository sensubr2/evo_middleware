/***************************************************************************
*     Copyright (c) 2002-2011, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: hdifront_sat_lnb.c $
* $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8 $
* $brcm_Date: 10/21/11 9:14p $
*
* Module Description: HDI 4.2 RF Front End LNB Control for Satellite
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/frontend/hdifront_sat_lnb.c $
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8   10/21/11 9:14p ksk
* CSP461852: Condition check bug fix.
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   10/21/11 8:59p ksk
* CSP461852: Made LnbFault check optional
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   10/21/11 7:56p ksk
* CSP466592: Supported alternative pinmux setting
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   10/20/11 8:13p ksk
* CSP461852: Fixed LSL9492LNB_TONE_EXTERNAL from wrong value.
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   10/20/11 4:10p ksk
* CSP461852: Added LNBP fault recovery.
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   10/20/11 3:07a ksk
* CSP461852: Added LNB fault check.
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   10/5/11 1:17a ksk
* CSP456646: Add ISL9492 to LNBP
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/15/11 9:42p ksk
* CSP455966: Moving LNBP controller from nexus to HDI layer.
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:43p sureshkn
* CSP447275: Port Nexus based HDI4 for 7358
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3/1   4/29/09 3:56p cnovak
* CSP226228: Move towards a standard naming convention for our functions.
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/ksk_NDS_HDI4_M3_client/2   2/19/09 4:42a ksk
* CSP209638: To move LNBP config from bspcfg.h to bspcfg.c
*
* 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/ksk_NDS_HDI4_M3_client/1   2/15/09 10:08p ksk
* CSP209638: Porting to Nexus
*
*
***************************************************************************/

#include "bstd.h"
#include "bdbg.h"
#include "bkni.h"

#include "ucos.h"
#include "hditype.h"
#include "hdifront_sat_lnb.h"
#ifndef NEXUS_BCM_HDI_TWEAK
#include "pinmux.h"
#endif //!NEXUS_BCM_HDI_TWEAK
#include "nexus_platform.h"
#include "nexus_i2c.h"
#include "nexus_frontend_satellite.h"

BDBG_MODULE(hdifront_sat_lnb);

#if BSPCFG_LNBP_LNBH23/*LNBH23*/
#define LNBH23_ITEST                    0x00/*0x00 Minimum output current diagnostic threshold = 6mA*//*0x02 Minimum output current diagnostic threshold = 12mA*/
#define LNBH23_TONE                        0x00/*0x00 22 kHz controlled by DSQIN pin (only if TTX=1)*//*0x20 22 kHz tone output is always activated*/
#define LNBH23_TTX                        0x00/*0x00 VoRX output is ON, VoTX Tone generator output is OFF*//*0x40 VoRX output is ON, VoTX Tone generator output is ON*/
#define LNBH23_PCL                        0x00/*0x00 Pulsed (Dynamic) current limiting is selected*//*0x80 Static current limiting is selected*/
/*Data defines*/
#define VOLTAGE_REG_SELVTOP_DISABLE        (LNBH23_ITEST | 0x04 | LNBH23_TONE | LNBH23_TTX)
#define VOLTAGE_REG_SELVTOP_ENABLE        (LNBH23_ITEST | 0x04 | LNBH23_TONE | LNBH23_TTX)
#define VOLTAGE_REG_DISABLE                (LNBH23_ITEST | 0x00 | LNBH23_TONE | LNBH23_TTX)
#define VOLTAGE_REG_VOUT_13V            (LNBH23_ITEST | 0x04 | LNBH23_TONE | LNBH23_TTX)
#define VOLTAGE_REG_VOUT_14V            (LNBH23_ITEST | 0x14 | LNBH23_TONE | LNBH23_TTX)
#define VOLTAGE_REG_VOUT_18V            (LNBH23_ITEST | 0x0C | LNBH23_TONE | LNBH23_TTX)
#define VOLTAGE_REG_VOUT_19V            (LNBH23_ITEST | 0x1C | LNBH23_TONE | LNBH23_TTX)
#define VOLTAGE_REG_WRITE_BYTES_NUM        1
#define VOLTAGE_REG_READ_BYTES_NUM        0
#elif BSPCFG_LNBP_A8293/*LNBP_A8293*/
#define A8290LNB_CTR1_ADDR_MASK            0x00  /* 1: Control register 0 0: Control register 0*/
#define A8290LNB_CTR2_ADDR_MASK            0x80  /* 1: Control register 1 0: Control register 0*/
#define A8290LNB_ODT_MASK                0x10  /*Overcurrent disable time on*/
#define A8290LNB_ENB_MASK                0x20  /*Enable LNB1 Output*/
#define A8290LNB_DIS_MASK                0x00  /*Enable LNB1 Output*/
#define A8290LNB_13VSEL_MASK            0x03  /*LNB Low range(LNB v13.709)*/
#define A8290LNB_14VSEL_MASK            0x07  /*LNB Low range(LNB v14.709)*/
#define A8290LNB_18VSEL_MASK            0x0A  /* LNB High range(LNB v18.709)*/
#define A8290LNB_19VSEL_MASK            0x0E  /*LNB Low range(LNB v19.709)*/
#define A8290LNB_TMODE_MASK                0x01  /* 0: external Tone, 1:internal Tone*/
#define A8290LNB_TGATE_MASK                0x02  /* 0: Tone Gated Off, 1:Tone Gated On*/
#define A8290LNB_CADT_MASK                0x04  /* 0: Cable Disconnect Test Off, 1:Cable Disconnect Test On*/
/*Data defines*/
#define VOLTAGE_REG_SELVTOP_DISABLE        (A8290LNB_CTR2_ADDR_MASK | A8290LNB_TMODE_MASK | A8290LNB_TGATE_MASK)
#define VOLTAGE_REG_SELVTOP_ENABLE        (A8290LNB_CTR2_ADDR_MASK | A8290LNB_TMODE_MASK | A8290LNB_TGATE_MASK)
#define VOLTAGE_REG_DISABLE             (A8290LNB_CTR1_ADDR_MASK | A8290LNB_DIS_MASK | A8290LNB_ODT_MASK | A8290LNB_13VSEL_MASK)
#define VOLTAGE_REG_VOUT_13V            (A8290LNB_CTR1_ADDR_MASK | A8290LNB_ENB_MASK | A8290LNB_ODT_MASK | A8290LNB_13VSEL_MASK)
#define VOLTAGE_REG_VOUT_14V            (A8290LNB_CTR1_ADDR_MASK | A8290LNB_ENB_MASK | A8290LNB_ODT_MASK | A8290LNB_14VSEL_MASK)
#define VOLTAGE_REG_VOUT_18V            (A8290LNB_CTR1_ADDR_MASK | A8290LNB_ENB_MASK | A8290LNB_ODT_MASK | A8290LNB_18VSEL_MASK)
#define VOLTAGE_REG_VOUT_19V            (A8290LNB_CTR1_ADDR_MASK | A8290LNB_ENB_MASK | A8290LNB_ODT_MASK | A8290LNB_19VSEL_MASK)
#define VOLTAGE_REG_WRITE_BYTES_NUM        1
#define VOLTAGE_REG_READ_BYTES_NUM        2
#elif BSPCFG_LNBP_ISL9492
#define BCF_MASK                                     0x01
#define OLF_MASK                                     0x02
#define OUVF_MASK                                 0x04
#define CABF_MASK                                 0x08
#define OTF_MASK                                     0x10
#define LSL9492LNB_TURN_ON_DEVICE        0x78
#define LSL9492LNB_CURRENT_LIMIT_DYNAMIC 0x44
#define LSL9492LNB_TONE_INTERNAL        0x20
#define LSL9492LNB_TONE_EXTERNAL        0x28
/*Data defines*/
#define VOLTAGE_REG_SELVTOP_DISABLE     0x48
#define VOLTAGE_REG_SELVTOP_ENABLE      0x40
#define VOLTAGE_REG_DISABLE             0x60
#define VOLTAGE_REG_VOUT_13V            0x70
#define VOLTAGE_REG_VOUT_14V            0x71
#define VOLTAGE_REG_VOUT_18V            0x72
#define VOLTAGE_REG_VOUT_19V            0x73
#define VOLTAGE_REG_WRITE_BYTES_NUM        1
#define VOLTAGE_REG_READ_BYTES_NUM        2
#else
/*BSPCFG_LNBP_ISL6423, BSPCFG_LNBP_ISL9491, BSPCFG_LNBP_ISL9492*/
/*Data defines*/
#define VOLTAGE_REG_SELVTOP_DISABLE     0x48
#define VOLTAGE_REG_SELVTOP_ENABLE      0x40
#define VOLTAGE_REG_DISABLE             0x60
#define VOLTAGE_REG_VOUT_13V            0x70
#define VOLTAGE_REG_VOUT_14V            0x71
#define VOLTAGE_REG_VOUT_18V            0x72
#define VOLTAGE_REG_VOUT_19V            0x73
#define VOLTAGE_REG_WRITE_BYTES_NUM        1
#define VOLTAGE_REG_READ_BYTES_NUM        0
#endif

typedef struct
{
    NEXUS_I2cHandle i2cHandle;
    NEXUS_GpioHandle hGpioLnbFault;
    ULONG             ulI2cBus;
    ULONG             ulI2cAddress;
    BOOLEAN            bIsSelTopUsed;
    NEXUS_FrontendDiseqcToneMode eToneMode;
    NEXUS_GpioValue LnbfaultValue;
    BOOLEAN            bIsLnbFaultDectionSupported;

} LNB_Config;

typedef struct
{
    LNB_Config lnbCfg[BSPCFG_NUM_SATTUNERS];
}HDIFRONT_SAT_Lnb;

HDIFRONT_SAT_Lnb gSatLnbContext;

/************************************************************************
 *    Private Functions
 ***********************************************************************/
static HDI_STATUS BCMFRONT_P_InitLNBController(DEVICE_NO device_no);

/****************************************************************************
****************************************************************************/
HDI_STATUS BCMFRONT_InitLNB(DEVICE_NO device_no)
{
    BERR_Code rc = BERR_SUCCESS;
    HDIFRONT_SAT_Lnb *pSatLnbContext = &gSatLnbContext;
    LNB_Config *pLnbCfg;
    NEXUS_GpioSettings gpioSettings;
    const FrontendConfig *pFrontendConfig = NULL;
    NEXUS_PlatformConfiguration platformConfiguration;

    memset(pSatLnbContext, 0x0, sizeof(HDIFRONT_SAT_Lnb));

    if(device_no > BSPCFG_NUM_SATTUNERS)
    {
        return (BERR_NOT_SUPPORTED);
    }

    pLnbCfg = &pSatLnbContext->lnbCfg[device_no];

    GetFrontendConfig(&pFrontendConfig);

    pLnbCfg->ulI2cBus = pFrontendConfig->sat[device_no].lnb.uI2cBusNumber;
    pLnbCfg->ulI2cAddress = pFrontendConfig->sat[device_no].lnb.uI2cAddress;
    pLnbCfg->bIsSelTopUsed = pFrontendConfig->sat[device_no].lnb.bIsSelTopUsed;
    pLnbCfg->eToneMode = pFrontendConfig->sat[device_no].diseqc.eToneMode;
    pLnbCfg->bIsLnbFaultDectionSupported    = pFrontendConfig->sat[device_no].lnb.lnbFault.bIsLnbFaultDectionSupported;

    NEXUS_Platform_GetConfiguration(&platformConfiguration);

    pLnbCfg->i2cHandle = platformConfiguration.i2c[pLnbCfg->ulI2cBus];

    if((pLnbCfg->bIsLnbFaultDectionSupported == TRUE) &&
        (pFrontendConfig->sat[device_no].lnb.lnbFault.detectGpioPin != BSPCFG_GPIO_NOT_USED))
    {
#ifndef NEXUS_BCM_HDI_TWEAK
        /*Changed pinmux as gpio*/
        BSPCFG_Pinmux_SetAlternative(pFrontendConfig->sat[device_no].lnb.lnbFault.detectGpioPin, 0);
#endif //!NEXUS_BCM_HDI_TWEAK
        pLnbCfg->LnbfaultValue = pFrontendConfig->sat[device_no].lnb.lnbFault.faultValue;

        /*Gpio open*/
        NEXUS_Gpio_GetDefaultSettings(pFrontendConfig->sat[device_no].lnb.lnbFault.detectGpioPin>>16, &gpioSettings);

        gpioSettings.mode = NEXUS_GpioMode_eInput;

        pLnbCfg->hGpioLnbFault = NEXUS_Gpio_OpenAux(pFrontendConfig->sat[device_no].lnb.lnbFault.detectGpioPin, &gpioSettings);

        if(pLnbCfg->hGpioLnbFault == NULL)
        {
            //BDBG_ERR(("Lnb fault dection pin is not gpio pin"));
        }
    }

    rc = BCMFRONT_P_InitLNBController(device_no);

    if (rc != BERR_SUCCESS)
    {
        //BDBG_ERR(( "Unable to init LNB controller attached to device %ld", device_no));
    }

    return(rc);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS BCMFRONT_EnableLNB(DEVICE_NO device_no, POLARISATION signal_polarisation)
{
    BERR_Code rc = BERR_SUCCESS;
    HDIFRONT_SAT_Lnb *pSatLnbContext = &gSatLnbContext;
    LNB_Config *pLnbCfg;
    uint8_t uData;

    //BDBG_ERR(("BCMFRONT_EnableLNB Forcefully return !!!"));

    return TRUE;

    if(device_no > BSPCFG_NUM_SATTUNERS)
    {
        return (BERR_NOT_SUPPORTED);
    }
    pLnbCfg = &pSatLnbContext->lnbCfg[device_no];

    if( signal_polarisation < VERTICAL || signal_polarisation > RHCP)
    {
        return (BERR_NOT_SUPPORTED);
    }

#if BSPCFG_LNBP_ISL9492
    uData = LSL9492LNB_TURN_ON_DEVICE;

    rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

    if (rc != BERR_SUCCESS)
    {
        //BDBG_ERR(("BCMFRONT_EnableLNB failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
    }
#endif
    /*SelTop don't need I2c communication for voltage setting*/
    if(pLnbCfg->bIsSelTopUsed == FALSE)
    {
        switch (signal_polarisation)
        {
            case HORIZONTAL:
            case LHCP:
                uData = VOLTAGE_REG_VOUT_18V;
            break;
            case VERTICAL:
            case RHCP:
                uData = VOLTAGE_REG_VOUT_13V;
            break;
            default:
                uData = VOLTAGE_REG_VOUT_13V;
            break;
        }

        rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

        if (rc != BERR_SUCCESS)
        {
            //BDBG_ERR(("BCMFRONT_EnableLNB failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
        }
    }

    return(rc);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS BCMFRONT_DisableLNB(DEVICE_NO device_no)
{
    LNB_Config *pLnbCfg;
    uint8_t uData;
    BERR_Code             rc                 = BERR_SUCCESS;
    HDIFRONT_SAT_Lnb *pSatLnbContext = &gSatLnbContext;

    if(device_no > BSPCFG_NUM_SATTUNERS)
    {
        return (BERR_NOT_SUPPORTED);
    }

    pLnbCfg = &pSatLnbContext->lnbCfg[device_no];

    uData = VOLTAGE_REG_DISABLE;

    rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

    if (rc != BERR_SUCCESS)
    {
        //BDBG_ERR(("BCMFRONT_DisableLNB failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
    }

    return(rc);
}

/****************************************************************************
****************************************************************************/
BOOLEAN BCMFRONT_GetLnbFault(DEVICE_NO device_no)
{
    NEXUS_GpioStatus gpioStatus;
    LNB_Config             *pLnbCfg;
    HDIFRONT_SAT_Lnb     *pSatLnbContext    = &gSatLnbContext;
    BOOLEAN bIsLnbFault = FALSE;
#if BSPCFG_LNBP_ISL9492
    BERR_Code rc = BERR_SUCCESS;
    uint8_t LnbpStatus=0;
#endif

    if(device_no > BSPCFG_NUM_SATTUNERS)
    {
        return bIsLnbFault;
    }

    pLnbCfg = &pSatLnbContext->lnbCfg[device_no];

    if(pLnbCfg->bIsLnbFaultDectionSupported == FALSE)
    {
        /*Return just no Fault*/
        return bIsLnbFault;
    }

    if(pLnbCfg->hGpioLnbFault)
    {
        NEXUS_Gpio_GetStatus(pLnbCfg->hGpioLnbFault, &gpioStatus);
        bIsLnbFault = (BOOLEAN)(gpioStatus.value == pLnbCfg->LnbfaultValue);
    }
    else
    {
        /*If H/W can support this through I2c, write code here*/
#if BSPCFG_LNBP_ISL9492
        rc = NEXUS_I2c_ReadNoAddr(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, &LnbpStatus, VOLTAGE_REG_READ_BYTES_NUM);

        if (rc != BERR_SUCCESS)
        {
            //BDBG_ERR(("BCMFRONT_GetLnbFault failed in power-on initialization for LNBP_ISL9492"));
            bIsLnbFault = TRUE;
        }

        /*Out voltage*/
        if(LnbpStatus & OUVF_MASK)
        {
            bIsLnbFault = TRUE;
        }
#endif
    }
    return bIsLnbFault;
}

/****************************************************************************
****************************************************************************/
void BCMFRONT_RecoverLnbFault(DEVICE_NO device_no)
{
    HDIFRONT_SAT_Lnb *pSatLnbContext = &gSatLnbContext;
    LNB_Config *pLnbCfg;

    if(device_no > BSPCFG_NUM_SATTUNERS)
    {
        return;
    }

    pLnbCfg = &pSatLnbContext->lnbCfg[device_no];

    if(pLnbCfg->bIsLnbFaultDectionSupported == FALSE)
    {
        /*Nothing to do*/
        return;
    }

    /*
        What is required to recover LNBP?
        Just init will wok for all LNBP.
    */
    BCMFRONT_P_InitLNBController(device_no);
}


/****************************************************************************
****************************************************************************/
static HDI_STATUS BCMFRONT_P_InitLNBController(DEVICE_NO device_no)
{
    BERR_Code rc = BERR_SUCCESS;
    HDIFRONT_SAT_Lnb *pSatLnbContext = &gSatLnbContext;
    LNB_Config *pLnbCfg;
    uint8_t uData;

    if(device_no > BSPCFG_NUM_SATTUNERS)
    {
        return (BERR_NOT_SUPPORTED);
    }

    pLnbCfg = &pSatLnbContext->lnbCfg[device_no];

#if BSPCFG_LNBP_A8293
        /*A8293 need power-on initialization. Initialization will be by reading status register*/
        {
            uint8_t LnbpStatus;

            rc = NEXUS_I2c_ReadNoAddr(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, &LnbpStatus, VOLTAGE_REG_READ_BYTES_NUM);

            if (rc != BERR_SUCCESS)
            {
                //BDBG_ERR(("BCMFRONT_P_InitLNBController failed in power-on initialization for LNBP_A8293"));
            }
        }
#elif BSPCFG_LNBP_ISL9492
        /*Turn on DEVICES*/
        uData = LSL9492LNB_TURN_ON_DEVICE;

        rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

        if (rc != BERR_SUCCESS)
        {
            //BDBG_ERR(("BCMFRONT_P_InitLNBController failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
        }
        /*Set current Limit*/
        uData = LSL9492LNB_CURRENT_LIMIT_DYNAMIC;

        rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

        if (rc != BERR_SUCCESS)
        {
            //BDBG_ERR(("BCMFRONT_P_InitLNBController failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
        }
        /*Set Tone Modet*/
        switch(pLnbCfg->eToneMode)
        {
            case NEXUS_FrontendDiseqcToneMode_eTone:
                    uData = LSL9492LNB_TONE_EXTERNAL;
                    break;

            case NEXUS_FrontendDiseqcToneMode_eEnvelope:
                    uData = LSL9492LNB_TONE_INTERNAL;
                    break;

            default:
                    uData = LSL9492LNB_TONE_INTERNAL;
                    break;
        }

        rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

        if (rc != BERR_SUCCESS)
        {
            //BDBG_ERR(("BCMFRONT_P_InitLNBController failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
        }
#endif


    if(pLnbCfg->bIsSelTopUsed == TRUE)
    {
        uData = VOLTAGE_REG_SELVTOP_ENABLE;
    }
    else
    {
        uData = VOLTAGE_REG_SELVTOP_DISABLE;
    }

    rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

    if (rc != BERR_SUCCESS)
    {
        //BDBG_ERR(("BCMFRONT_P_InitLNBController failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
    }

    if(pLnbCfg->bIsSelTopUsed == FALSE)
    {
        /* Setup external voltage regulators to output 13v as default*/
        uData = VOLTAGE_REG_VOUT_13V;

        rc = NEXUS_I2c_Write(pLnbCfg->i2cHandle, pLnbCfg->ulI2cAddress, 0x00, &uData, VOLTAGE_REG_WRITE_BYTES_NUM);

        if (rc != BERR_SUCCESS)
        {
            //BDBG_ERR(("BCMFRONT_P_InitLNBController failed on BREG_I2C_Write: address = %d, uData=%d", pLnbCfg->ulI2cAddress, uData));
        }
    }

    return(rc);
}


