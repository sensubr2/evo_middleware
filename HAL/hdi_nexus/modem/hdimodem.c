/***************************************************************************
 *  Copyright (c) 2005-2009, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdimodem.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/3 $
 * $brcm_Date: 4/29/09 3:56p $
 *
 * Module Description: NDS Hardware Driver Interface - PSTN Modem
 *
 * Created: 04/19/2004 by LinCheng Wang
 *
 * $brcm_Log: /HDI/Hdi_4/modem/hdimodem.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/3   4/29/09 3:56p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/2   4/24/09 2:15p cnovak
 * CSP226246: Remove unused header files.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_MX_Int/cnovak_NDS_HDI4_M3/1   4/24/09 11:11a cnovak
 * CSP207421: Clean out modem driver. We don't support modem on this
 * driver tree -- at least not at the moment.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_MX/1   4/23/08 1:25p cnovak
 * CSP164060: Move to new version of XTV header files - replace xtype with
 * xtvtypes
 * 
 * cnovak_97454_NDS_HDI4/1   9/17/07 6:02p cnovak
 * CSP114793:
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdimodem.h"

#include "bstd.h"
#include "berr.h"
#include "bdbg.h"

#include "hdimodem_impl.h"

BDBG_MODULE(hdimodem);

/****************************************************************************
    Macro and Constant Definitions
****************************************************************************/

/****************************************************************************
    Context
****************************************************************************/
typedef struct {

} BCMMODEM_P_Context;

/****************************************************************************
    Global Variables
****************************************************************************/
static BCMMODEM_P_Context gModemContext;
static BCMMODEM_P_Context * g_pModem = NULL;

/*****************************************************************************
 ****************************************************************************/
HDI_STATUS 
BCMMODEM_Init(void)
{
    g_pModem = &gModemContext;
    
    return OK;
}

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

