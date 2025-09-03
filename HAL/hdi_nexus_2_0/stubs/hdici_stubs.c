/****************************************************************************
 *     Copyright (c) 2008-2010, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdici_stubs.c $
 * $brcm_Revision: ksk_NDS_HDI4_M3.1/3 $
 * $brcm_Date: 5/4/10 8:02p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/stubs/hdici_stubs.c $
 * 
 * ksk_NDS_HDI4_M3.1/3   5/4/10 8:02p ksk
 * CSP313319: Add stubs for DVBCI
 ***************************************************************************/
#include "type.h"
#include "hditype.h"
#include "hdicicam.h"

#include "bstd.h"
#include "bkni.h"
#include "bint.h"

BDBG_MODULE(hdici);


/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICiInit(void)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiSetOperatingMode(CI_OPERATING_MODE cam_mode)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiRouteSlot(DEVICE_NO tuner_device_id, USHORT slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiUnRouteSlot(USHORT slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifyCamPmt(UBYTE *pmt, USHORT pmt_length, USHORT slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiStartDescramble(USHORT  *pid, UBYTE number_of_pids, USHORT  slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiStopDescramble(USHORT slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiHcRelease(USHORT slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifyMmiClosed(UBYTE mmi_id, USHORT slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifyUserResponse(UBYTE            mmi_id, 
                        CI_MMI_TYPE      mmi_type, 
                        CI_MMI_RESPONSE  *response,
                        USHORT           slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDICiNotifySelect(ULONG appli_id, USHORT slot_id)
{
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

