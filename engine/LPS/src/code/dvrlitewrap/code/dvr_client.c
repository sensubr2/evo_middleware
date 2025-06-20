/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dvr_client.c
 *  \brief Client module wrapper for DVR Lite Box
 *
 *  This Module defines the DVRLite wrapper client interface exposed to appengine
 *
 *  \see dvr_client.h
 *
 *  $$Author: pranayJ $
 *  $Revision:   1.30.1.15  $$Date:   Aug 13 2009 14:26:02  $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <string.h>
#include <time.h>

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apievent.h"
#include "apirtc.h"
#include "apidld.h"
#include "apicaprv.h"
#include "coredbg.h"
#include "apixdbg.h"


/*PSCLite Specific Headers*/
#include "p37_client.h"

/*AppEngine Specific Headers */
#include "memcfg.h"
#include "dvrwrapper.h"
#include "dvr_client.h"

#include "lps_debug.h"


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/


/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/


/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/
/*********************************************************************/
/* Function: DVR_CLIENT_Add                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_Add(_in_ XUCHAR * client_name,
        _out_ XCLIENT_ID *pClient_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_Add ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_Add(client_name,pClient_id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_Add(client_name,pClient_id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_Add : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_Delete                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_Delete(_in_ XCLIENT_ID client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_Delete ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_Delete(client_id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_Delete(client_id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_Delete : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_Open                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_Open(_in_ XCLIENT_ID client_id,
        _in_ XCLIENT_NOTIFY_TYPE notify_type,
        _in_ XCLIENT_notifyFUNC func)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_Open ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_Open(client_id,notify_type,func);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_Open(client_id,notify_type,func);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_Open : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_Close                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_Close(_in_ XCLIENT_ID client_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_Close ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_Close(client_id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_Close(client_id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_Close : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_Lock                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_Lock(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_Lock ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_Lock();
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_Lock();
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_Lock : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_Unlock                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_Unlock(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_Unlock ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_Unlock();
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_Unlock();
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_Unlock : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_IsOpen                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_IsOpen(_in_ XCLIENT_ID client_id,
                               _out_ XBOOL* pIsOpen)
{
    XSTATUS xstatus = XSTATUS_OK;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_IsOpen ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_IsOpen(client_id, pIsOpen);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_IsOpen(client_id, pIsOpen);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_IsOpen : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_FindByName                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_FindByName(_in_ XUCHAR * client_name,
                   _out_ XCLIENT_ID *pClient_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_FindByName ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = XCLIENT_FindByName(client_name,pClient_id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_FindByName(client_name,pClient_id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_FindByName : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*************************************************************************************
    Get and Set APIs shall go to only PSCLite in LIVE Mode and only XTV in PVR Mode
*************************************************************************************/

/*********************************************************************/
/* Function: DVR_CLIENT_SetPropNumber                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
        _in_ XCLIENT_PROP prop_num,
        _in_ XULONG         val)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_SetPropNumber ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_SetPropNumber(client_id,prop_num,val);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_SetPropNumber(client_id,prop_num,val);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_SetPropNumber : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_SetPropString                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP  prop_num,
            _in_ XUCHAR         *str)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_SetPropString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_SetPropString(client_id,prop_num,str);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_SetPropString(client_id,prop_num,str);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_SetPropString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_SetPropData                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _in_ XCDATA         *pData)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_SetPropData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_SetPropData(client_id,prop_num,pData);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_SetPropData(client_id,prop_num,pData);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_SetPropData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_GetPropNumber                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_GetPropNumber ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_GetPropNumber(client_id,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_GetPropNumber(client_id,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_GetPropNumber : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_GetPropString                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_GetPropString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_GetPropString(client_id,prop_num,pStr);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_GetPropString(client_id,prop_num,pStr);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_GetPropString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_GetPropData                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XDATA          *pData)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_GetPropData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_GetPropData(client_id,prop_num,pData);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_GetPropData(client_id,prop_num,pData);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_GetPropData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CLIENT_GetPropertyInfo                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
        _out_ XUSHORT *pNum_items,
        _out_ XPROP_TYPE *pProp_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CLIENT_GetPropertyInfo ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCLIENT_GetPropertyInfo(prop_num,pNum_items,pProp_type);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCLIENT_GetPropertyInfo(prop_num,pNum_items,pProp_type);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CLIENT_GetPropertyInfo : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

