/***************************************************************************
*     Copyright (c) 2002-2008, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: hdifront_sat_lnb_a8286.c $
* $brcm_Revision: agadre_NDS_HDI4_MX/1 $
* $brcm_Date: 4/18/08 10:51a $
*
* Module Description: HDI 4.2 RF Front End LNB Control for Satellite
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/frontend/hdifront_sat_lnb_a8286.c $
* 
* agadre_NDS_HDI4_MX/1   4/18/08 10:51a agadre
* CSP163500:
* 
* 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_MX/1   4/1/08 2:49p cnovak
* CSP160776: Add second LNB channel to the configuration array.
* 
* 97454_NDS_HDI4_Integration/songw_97454_NDS_HDI4/3   11/15/07 10:13a songw
* CSP139030: Add the return code for BREG_I2C_Write
* 
* 97454_NDS_HDI4_Integration/songw_97454_NDS_HDI4/2   10/25/07 12:15p songw
* CSP139030: Establish LNB-attach-Tuner concept and make code more
* flexible
* 
* 97454_NDS_HDI4_Integration/songw_97454_NDS_HDI4/1   10/25/07 11:10a songw
* CSP139030: Added correct programming to ISL6423
* 
* cnovak_97454_NDS_HDI4/2   9/20/07 12:51p cnovak
* CSP114980: HDI 4 implemenation
* 
* cnovak_97454_NDS_HDI4/1   9/17/07 6:00p cnovak
* CSP114793:
* 
***************************************************************************/

#include "type.h"
#include "ucos.h"
#include "bchp_gio.h"
#include "bchp_sun_top_ctrl.h"

#include "balcore_base.h"

#include "hditype.h"
#include "hdifront_sat_lnb.h"

BDBG_MODULE(hdifront_sat_lnb);

#define MAX_NUM_LNBS_SUPPORTED  2

#define LNB_POWER_MASK        0xC0
#define LNB_POWER_UNDEF        0x00    //Power   Control 2Bit (B7,B6)  00:Undef, 01:Off, 10:On
#define LNB_POWER_OFF        0x40    
#define LNB_POWER_ON        0x80

#define LNB_VOLTA_MASK        0x30
#define LNB_VOLTA_UNDEF        0x00    //Voltage Control 2Bit (B5,B4)  00:Undef, 01:13V 10:18V 11:20V
#define LNB_VOLTA_13V        0x10
#define LNB_VOLTA_18V        0x20
#define LNB_VOLTA_20V        0x30

#define LNB_22KHZ_MASK        0x0C
#define LNB_22KHZ_UNDEF        0x00    //22KHz   Control 2Bit (B3,B2)  00:Undef, 01:Off 10:On
#define LNB_22KHZ_OFF        0x04
#define LNB_22KHZ_ON        0x08   

/* by lhb to control LNBP(A8286) */
/* A8286 control bits */
#define A8286_CTL_VSEL0            0x01
#define    A8286_CTL_VSEL1            0x02
#define    A8286_CTL_VSEL2            0x04
#define    A8286_CTL_VSEL3            0x08
#define    A8286_CTL_ODT            0x10
#define    A8286_CTL_ENB            0x20
#define    A8286_CTL_CH            0x40
#define    A8286_CTL_ADD            0x80
#define    A8286_CTL_TONE_MODE        0x01
#define    A8286_CTL_TONE_GATE        0x02
#define    A8286_CTL_CADT            0x04

/* A8286 status 1 bits */
#define    A8286_STAT1_DIS_CH1        0x01    // LNB Output Disabled (channel 1)
#define    A8286_STAT1_DIS_CH2        0x02    // LNB Output Disabled (channel 2)
#define    A8286_STAT1_OCP_CH1        0x04    // Overcurrent (channel 1)
#define    A8286_STAT1_OCP_CH2        0x08    // Overcurrent (channel 2)
#define    A8286_STAT1_PNG_CH1        0x10    // Power Not Good (channel 1)
#define    A8286_STAT1_PNG_CH2        0x20    // Power Not Good (channel 2)
#define    A8286_STAT1_TSD            0x40    // Thermal Shutdown
#define    A8286_STAT1_VUV            0x80    // Vin Undervoltage

/* A8286 status 2 bits */
#define    A8286_STAT2_CAD_CH1        0x01    // Cable Disconnected (channel 1)
#define    A8286_STAT2_CAD_CH2        0x02    // Cable Disconnected (channel 2)
#define    A8286_STAT2_TDET_CH1    0x04    // Tone Detect (channel 1)
#define    A8286_STAT2_TDET_CH2    0x08    // Tone Detect (channel 2)

#define LNB_A8286_I2C_ADDR       BSPCFG_LNB_I2C_ADDR0    // A8286 LNB Supply & Control Voltage Regulator

#define ARRAY_SIZE(x)  (sizeof(x) / sizeof(x[0]))

typedef struct {
    ULONG ulI2cBus;
    ULONG ulI2cAddress;
    DEVICE_NO AttchedTuner;
} LNB_Config;

static const LNB_Config astLNBConfigList[] = {
    {BSPCFG_LNB_I2C_BUS, BSPCFG_LNB_I2C_ADDR0, 0},
    {BSPCFG_LNB_I2C_BUS, BSPCFG_LNB_I2C_ADDR0, 1},
};

static uint8_t  current_lnb_status[] = {
    LNB_POWER_ON | LNB_VOLTA_13V | LNB_22KHZ_OFF,
    LNB_POWER_ON | LNB_VOLTA_13V | LNB_22KHZ_OFF,
};

/************************************************************************
 *    Private Functions
 ***********************************************************************/
static BERR_Code hdifront_InitLNBController(DEVICE_NO device_no);
static int       hdifront_GetAttachedLNB(DEVICE_NO device_no);
static BERR_Code hdifront_ReadLNB(BREG_I2C_Handle lnb_i2c_handle, uint8_t i2c_dev_addr, uint8_t *param);
static BERR_Code hdifront_WriteLNB(BREG_I2C_Handle lnb_i2c_handle, uint8_t i2c_dev_addr, uint8_t param);
static BERR_Code hdifront_SetLNB(int lnb_no, int power, int voltage, int signal22khz);

/****************************************************************************
****************************************************************************/
BERR_Code 
hdifront_InitLNB(DEVICE_NO device_no)
{
    BERR_Code rc = BERR_SUCCESS;

    rc = hdifront_InitLNBController(device_no);
    if (rc != BERR_SUCCESS) {
        BDBG_ERR(( "Unable to init LNB controller attached to device %ld", device_no));
    }

    return(rc);
}

/****************************************************************************
****************************************************************************/
BERR_Code 
hdifront_EnableLNB(DEVICE_NO device_no, POLARISATION signal_polarisation)
{
    uint8_t param = 0;
    uint8_t i2c_dev_addr;
    BREG_I2C_Handle lnb_i2c_handle;
    BERR_Code rc = BERR_SUCCESS;
    int lnb_no;

    lnb_no = hdifront_GetAttachedLNB(device_no);
    if (lnb_no < 0) {
        BDBG_ERR(("hdifront_EnableLNB cannot find attached LNB for device %ld", device_no));
        return(BERR_INVALID_PARAMETER);
    }

    /* Get handle to I2C device so we can write directly to the ISL6423 */
    lnb_i2c_handle = balcore_get_i2c(astLNBConfigList[lnb_no].ulI2cBus);
    i2c_dev_addr = astLNBConfigList[lnb_no].ulI2cAddress;

    switch (signal_polarisation) {
        case HORIZONTAL:
        case LHCP:
            param = LNB_VOLTA_18V;
            break;
        case VERTICAL:
        case RHCP:
            param = LNB_VOLTA_13V;
            break;
    }

    rc = hdifront_SetLNB(lnb_no, LNB_POWER_ON, param, LNB_22KHZ_ON);
    if (rc != BERR_SUCCESS) {
        BDBG_ERR(("hdifront_InitLNBController failed on device %ld", device_no));
    }

    return(rc);
}

/****************************************************************************
****************************************************************************/
BERR_Code 
hdifront_DisableLNB(DEVICE_NO device_no)
{
    BERR_Code rc = BERR_SUCCESS; 
    int lnb_no;

    lnb_no = hdifront_GetAttachedLNB(device_no);
    if (lnb_no < 0) {
        BDBG_ERR(("hdifront_EnableLNB cannot find attached LNB for device %ld", device_no));
        return(BERR_INVALID_PARAMETER);
    }

    rc = hdifront_SetLNB(lnb_no, LNB_POWER_OFF, LNB_VOLTA_UNDEF, LNB_22KHZ_UNDEF);
    if (rc != BERR_SUCCESS) {
        BDBG_ERR(("hdifront_InitLNBController failed on device %ld", device_no));
    }

    return(rc);
}

/****************************************************************************
****************************************************************************/
static BERR_Code 
hdifront_InitLNBController(DEVICE_NO device_no)
{
    BERR_Code rc = BERR_SUCCESS;
    int lnb_no;

    lnb_no = hdifront_GetAttachedLNB(device_no);
    if (lnb_no < 0) {
        BDBG_ERR(("hdifront_InitLNBController cannot find attached LNB for device %ld", device_no));
        return(BERR_INVALID_PARAMETER);
    }

    rc = hdifront_SetLNB(lnb_no, LNB_POWER_ON, LNB_VOLTA_13V, LNB_22KHZ_ON);
    if (rc != BERR_SUCCESS) {
        BDBG_ERR(("hdifront_InitLNBController failed on device %ld", device_no));
    }

    return(rc);
}

/****************************************************************************
****************************************************************************/
static int 
hdifront_GetAttachedLNB(DEVICE_NO device_no)
{
    int i;

    for (i = 0; i < ARRAY_SIZE(astLNBConfigList); i++) {
        if (astLNBConfigList[i].AttchedTuner == device_no) {
            return i;
        }
    }

    return (-1);
}

/****************************************************************************
****************************************************************************/
static BERR_Code
hdifront_ReadLNB(BREG_I2C_Handle lnb_i2c_handle, uint8_t i2c_dev_addr, uint8_t *param)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (BREG_I2C_ReadNoAddr(lnb_i2c_handle, i2c_dev_addr, param, 2) == BERR_SUCCESS)
            break;
    }       

    if (i==10) {
        BDBG_ERR(("A8286 I2C read error value:%X", param));
        return (BERR_NOT_INITIALIZED);
    } else {
        return (BERR_SUCCESS);
    }

}

/****************************************************************************
****************************************************************************/
static BERR_Code
hdifront_WriteLNB(BREG_I2C_Handle lnb_i2c_handle, uint8_t i2c_dev_addr, uint8_t param)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (BREG_I2C_WriteNoAddr(lnb_i2c_handle, i2c_dev_addr, &param, 1) == BERR_SUCCESS)
            break;
    }

    if (i==10) {
        BDBG_ERR(("A8286 I2C write error value:%X", param));
        return (BERR_NOT_INITIALIZED);
    } else {
        return (BERR_SUCCESS);
    } 
}

/****************************************************************************
****************************************************************************/
static BERR_Code
hdifront_SetLNB(int lnb_no, int power, int voltage, int signal22khz)
{
    uint8_t value1,value2;
    uint8_t getvalue[2];
    BERR_Code rc1,rc2,rc3,rc4;
    BREG_I2C_Handle lnb_i2c_handle; 
    uint8_t i2c_dev_addr;

    /* Get handle to I2C device so we can write directly */
    lnb_i2c_handle = balcore_get_i2c(astLNBConfigList[lnb_no].ulI2cBus);
    i2c_dev_addr = astLNBConfigList[lnb_no].ulI2cAddress;

    if (power != LNB_POWER_UNDEF)
        current_lnb_status[lnb_no] = ( current_lnb_status[lnb_no] & (~LNB_POWER_MASK) ) | power;
    if (voltage != LNB_VOLTA_UNDEF)
        current_lnb_status[lnb_no] = ( current_lnb_status[lnb_no] & (~LNB_VOLTA_MASK) ) | voltage;
    if (signal22khz != LNB_22KHZ_UNDEF)
        current_lnb_status[lnb_no] = ( current_lnb_status[lnb_no] & (~LNB_22KHZ_MASK) ) | signal22khz;

    value1 = A8286_CTL_ODT;    // 0x10: B0-Overcurrent disable time on,  B7-Control0 address
    value2 = (A8286_CTL_ADD | A8286_CTL_TONE_MODE);
    // 0x83: B0-Internal Tone, B1-ToneGated Off, B7-Control1 address

    if ( (current_lnb_status[lnb_no] & LNB_POWER_MASK) == LNB_POWER_ON)
        value1 |= A8286_CTL_ENB;     //0x20: Power On 

    if ( (current_lnb_status[lnb_no] & LNB_VOLTA_MASK) == LNB_VOLTA_18V)
        value1 |= A8286_CTL_VSEL3 | A8286_CTL_VSEL1;        //0x0A: LNB 18V
    else if ( (current_lnb_status[lnb_no]&LNB_VOLTA_MASK) == LNB_VOLTA_13V)
        value1 |= A8286_CTL_VSEL1 |A8286_CTL_VSEL0;        //0x03: LNB 13V

    if ((current_lnb_status[lnb_no] & LNB_22KHZ_MASK) == LNB_22KHZ_ON)
        value2 |= A8286_CTL_TONE_MODE | A8286_CTL_TONE_GATE;     //0x03: 22KHz On, but we use EXTM to gate

    /* select channel */
    if(lnb_no == 1) {
        value1 |= A8286_CTL_CH;
        value2 |= A8286_CTL_CH;
    }

    rc1 = hdifront_WriteLNB(lnb_i2c_handle, i2c_dev_addr, value1);
    rc2 = hdifront_ReadLNB(lnb_i2c_handle, i2c_dev_addr, getvalue);
    rc3 = hdifront_WriteLNB(lnb_i2c_handle, i2c_dev_addr, value2);
    rc4 = hdifront_ReadLNB(lnb_i2c_handle, i2c_dev_addr, getvalue);


    if ( (rc1 == BERR_SUCCESS) && (rc2 == BERR_SUCCESS) && (rc3 == BERR_SUCCESS) && (rc4 == BERR_SUCCESS))
        return (BERR_SUCCESS);
    else
        return (BERR_NOT_INITIALIZED);
} 
