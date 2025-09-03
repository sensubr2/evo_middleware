/***************************************************************************
 *  Copyright (c) 2005-2009, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdimodem_stubs.c $
 * $brcm_Revision: cnovak_NDS_HDI4_M3/1 $
 * $brcm_Date: 4/28/09 10:57a $
 *
 * Module Description: NDS Hardware Driver Interface - PSTN Modem
 *
 * $brcm_Log: /HDI/Hdi_4/stubs/hdimodem_stubs.c $
 * 
 * cnovak_NDS_HDI4_M3/1   4/28/09 10:57a cnovak
 * CSP226608: Add API stubs
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdimodem.h"

#include "bstd.h"
#include "berr.h"
#include "bdbg.h"

BDBG_MODULE(hdimodem);

/****************************************************************************
    Macro and Constant Definitions
****************************************************************************/

/****************************************************************************
    Context
****************************************************************************/

/****************************************************************************
    Global Variables
****************************************************************************/

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetModemParameters (MODEM_PARAMS *modem_configuration_p)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDISetLineTxLevel (UBYTE tx_level)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIDisableOffHookDetection (BOOLEAN disabled)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIGetLineStatus (LINE_STATUSES *status_p)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIDialNumber (UBYTE *number_string_p)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIRequestModemTx (UBYTE  *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE  event_qualifier)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDICancelModemTx (void)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIPlaceModemOnHook (MODEM_HOOK_STATUSES *hook_status_p)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIResetModem (void)
{
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

