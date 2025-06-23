/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Booking module wrapper for DVRLite Box                *
*  File Name           :  dvr_ctlg.c                                            *
*  Author              :  Pranay Jain                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :   This Module defines the DVRLite wrapper Catalog interface exposed to appengine                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   pranayJ  $$Date:   Aug 13 2009 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include <string.h>
#include <time.h>

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

#include "xsignup.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apinvram.h"
#include "apimodem.h"
#include "apievent.h"
#include "apirtc.h"
#include "apidld.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "api_cmm.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*PSC Lite specific headers*/
#include "p37_ctlg.h"
#include "p37_client.h"

/* LPS */
#include "lpsapi_corestubs.h"
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "dvrwrapper.h"
#include "dvr_ctlg.h"

#include "lps_util.h"
#include "lps_xctlgser.h"
#include "lps_dvbeim.h"
#include "lps_debug.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define MAX_STRING_LENGTH (EPGE_MAX_XTV_BUFFER_SIZE)

/*******************************************************************************
*                            Enum Definiions                                   *
********************************************************************************/
typedef enum
_COPY_DIRECTION
{
    COPY_FROM_XTV_TO_PSCLITE,
    COPY_FROM_PSCLITE_TO_XTV
} COPY_DIRECTION;

/*******************************************************************************
*                            Strutures Definiions                              *
********************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
/* The below list is a map of Nvram slot numbers and corresponding XTV Prog IDs of the booked events.
Here index of this array corresponds to the NVRAM Slot Number and the value stored at that index is the XTV Prog ID*/
static ULONG f_xtv_prog_id_list[EPGE_NV_NUM_ALLOWED_BOOKINGS] = {0};

static XCATHANDLE f_psc_general_catalog_handle = XCATHANDLE_ILLEGAL;

static XCATHANDLE f_xtv_general_catalog_handle = XCATHANDLE_ILLEGAL;



/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
/**************************STATIC FUNCTION PROTOTYPES*****************************/

static void GetPSCProgHandlefromXTVProgID(XULONG xtv_prog_id, XUSHORT* psc_prog_id);

static void AddEventToXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id);

static void DeleteEventFromXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id);

static void InitialiseXTVProgIDList(void);

static XSTATUS CopyEvent(XPROGHANDLE* destinantion_prog_handle, XPROGHANDLE source_prog_handle,XLOCATOR_EVENT event_ref, XTIME start_time, COPY_DIRECTION direction, UBYTE ppv_nvram_slot_num);

static XSTATUS CopyPropertyData(XPROGHANDLE x_prog_handle, XPROGHANDLE p_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction);

static XSTATUS CopyPropertyString(XPROGHANDLE x_prog_handle, XPROGHANDLE p_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction);

static XSTATUS CopyPropertyBool(XPROGHANDLE x_prog_handle, XPROGHANDLE p_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction);

static XSTATUS CopyPropertyNumber(XPROGHANDLE x_prog_handle, XPROGHANDLE p_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction);

static void HandleBookingUpgrade(_in_ XCATHANDLE x_cat_handle, _in_ XPROGHANDLE x_prog_handle, _in_ XULONG xtv_prog_id);

static USHORT GetHiddenBookingNVRAMSlotFromEventRef(_in_ XLOCATOR_EVENT *event_ref);

/****************************************** DVR CATALOG ******************************************/


/*******************************************************************************
 *                        Public Function Definition                           *
 ******************************************************************************/


/************************************************************************************
The following APIs will use XTV catalog in PVR mode and PSC Catalog in Live mode
* @Start{
************************************************************************************/

/*********************************************************************/
/* Function: DVR_CATALOG_Lock                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_Lock ( _in_ XCATHANDLE cat_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_Lock ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_Lock(cat_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_Lock(cat_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_Lock : ",
        "Return Status = %u",xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetNumItems                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,_out_ XULONG     *p_num_entries )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetNumItems ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetNumItems(cat_handle,p_num_entries );
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetNumItems(cat_handle,p_num_entries );
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetNumItems : ",
        "Return Status = %u",xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindFirstType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindFirstType (_in_  XCATHANDLE       cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_out_ XPROGHANDLE   *p_prog_handle )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindFirstType ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindFirstType(cat_handle,sort_type,p_prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindFirstType(cat_handle,sort_type,p_prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindFirstType : ",
        "Return Status = %u",xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindNextType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindNextType (_in_  XCATHANDLE cat_handle,_in_  XSORT_FUNC_TYPE sort_type,_in_  XPROGHANDLE   prog_old,_out_ XPROGHANDLE   *pProg_new)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindNextType ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindNextType(cat_handle,sort_type,prog_old,pProg_new);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindNextType(cat_handle,sort_type,prog_old,pProg_new);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindNextType : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindPrevType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindPrevType (XCATHANDLE cat_handle,XSORT_FUNC_TYPE sort_type,XPROGHANDLE prog_old,XPROGHANDLE *pProg_new /* \XRPC OUT */ )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindPrevType ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindPrevType(cat_handle,sort_type,prog_old,pProg_new);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindPrevType(cat_handle,sort_type,prog_old,pProg_new);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindPrevType : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindById                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindById ( _in_  XCATHANDLE     cat_handle,_out_ XPROGHANDLE *p_prog_handle,_in_  XPROGRAM_ID    id)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindById ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindById(cat_handle,p_prog_handle,id);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindById(cat_handle,p_prog_handle,id);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindById : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindByRef                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindByRef (_in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *p_prog_handle,_in_  XLOCATOR_EVENT *x_event_ref,_in_  XTIME *pTime)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindByRef ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindByRef(cat_handle,p_prog_handle,x_event_ref,pTime);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindByRef(cat_handle,p_prog_handle,x_event_ref,pTime);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindByRef : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindByRefAll                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindByRefAll(_in_  XCATHANDLE cat_handle,_in_  XLOCATOR_EVENT *x_event_ref,_in_  XTIME *pTime,_out_ int *pNum_items_found,_out_ XPROGHANDLE *p_prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindByRefAll ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindByRefAll(cat_handle,x_event_ref,pTime,pNum_items_found,p_prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindByRefAll(cat_handle,x_event_ref,pTime,pNum_items_found,p_prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindByRefAll : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetItem                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetItem( _in_  XCATHANDLE cat_handle,_out_ XPROGHANDLE *p_prog_handle, _in_  XULONG item_index)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetItem ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetItem(cat_handle,p_prog_handle,item_index);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetItem(cat_handle,p_prog_handle,item_index);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetItem : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetIndex                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetIndex( _in_  XCATHANDLE cat_handle,_in_  XPROGHANDLE prog_handle,_out_ XULONG *pIndex)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetIndex ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetIndex(cat_handle,prog_handle,pIndex);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetIndex(cat_handle,prog_handle,pIndex);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetIndex : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetPropData                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropData(cat_handle,prog_handle,prop_num,pData);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropData(cat_handle,prog_handle,prop_num,pData);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetPropString                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str  )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropString(cat_handle,prog_handle,prop_num,str);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropString(cat_handle,prog_handle,prop_num,str);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetPropNumber                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropNumber ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropNumber(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropNumber(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropNumber : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetPropBool                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropBool (
        _in_  XCATHANDLE     cat_handle,
        _in_  XPROGHANDLE prog_handle,
        _in_  XCATALOG_PROP prop_num,
        _out_ XBOOL          *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropBool ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropBool(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropBool(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropBool : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/************************************************************************************
* @End }
************************************************************************************/

/************************************************************************************
* The following APIs are stubbed in PSC Lite hence all the calls will go to XTV only in PVR mode
* @Start{
************************************************************************************/

/*********************************************************************/
/* Function: DVR_CATALOG_Unlock                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_Unlock(_in_ XCATHANDLE cat_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_Unlock ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_Unlock(cat_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_Unlock(cat_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_Unlock : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_SetClient                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetClient ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetClient(catHandle,clientId);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetClient(catHandle,clientId);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetClient : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetClient                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetClient(_in_ XCATHANDLE catHandle ,_out_ XCLIENT_ID *pClientId)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetClient ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetClient(catHandle,pClientId);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetClient(catHandle,pClientId);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetClient : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_AddManualItem                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_AddManualItem (_in_  XCATHANDLE        cat_handle,_out_ XPROGHANDLE    *p_prog_handle ,_in_  XLOCATOR_EVENT    *x_event_ref ,_in_  XTIME *pTime ,_in_  XDURATION duration,_in_  XBOOKING_STRATEGY strategy,_in_  XRECORD_MAN_FREQUENCY Frequency)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_AddManualItem ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_AddManualItem (cat_handle,p_prog_handle,x_event_ref,pTime,duration,strategy,Frequency);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_AddManualItem (cat_handle,p_prog_handle,x_event_ref,pTime,duration,strategy,Frequency);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_AddManualItem : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_AddItemFromRB                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_AddItemFromRB (_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle, _out_ XPROGHANDLE *pNew_prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_AddItemFromRB ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_AddItemFromRB (cat_handle,prog_handle,pNew_prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_AddItemFromRB (cat_handle,prog_handle,pNew_prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_AddItemFromRB : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_AddIpProgramItem                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_AddIpProgramItem (_in_  XCATHANDLE          cat_handle,_out_ XPROGHANDLE        *p_prog_handle,_in_  XLOCATOR_IP_PROGRAM    *pIp_program,_in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_AddIpProgramItem ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_AddIpProgramItem(cat_handle,p_prog_handle,pIp_program,pBooking_params);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_AddIpProgramItem(cat_handle,p_prog_handle,pIp_program,pBooking_params);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_AddIpProgramItem : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_StartProcess                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_StartProcess ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_StartProcess(cat_handle,prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_StartProcess(cat_handle,prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_StartProcess : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FinishProcessAll                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FinishProcessAll (_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FinishProcessAll ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FinishProcessAll (cat_handle,do_commit);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FinishProcessAll (cat_handle,do_commit);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FinishProcessAll : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FreeProgramHandle                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FreeProgramHandle (_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FreeProgramHandle ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FreeProgramHandle (cat_handle,prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FreeProgramHandle : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_SetFilterData                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,_in_ XULONG data)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetFilterData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetFilterData(cat_handle,data);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetFilterData(cat_handle,data);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetFilterData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetFilterData                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetFilterData ( _in_  XCATHANDLE  cat_handle,_out_ XULONG *pData)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetFilterData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetFilterData(cat_handle,pData);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetFilterData(cat_handle,pData);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetFilterData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_VIEW_AddFilterParamString                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ const XUCHAR*  filter_param_str ,_in_ XBOOL is_last)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_VIEW_AddFilterParamString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_VIEW_AddFilterParamString(cat_handle,filter_param,filter_param_str,is_last);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_VIEW_AddFilterParamString(cat_handle,filter_param,filter_param_str,is_last);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_VIEW_AddFilterParamString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_VIEW_AddFilterParamUlong                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_VIEW_AddFilterParamUlong(   _in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XULONG  filter_param_ulong,_in_ XBOOL is_last)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_VIEW_AddFilterParamUlong ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_VIEW_AddFilterParamUlong(cat_handle,filter_param,filter_param_ulong,is_last);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_VIEW_AddFilterParamUlong(cat_handle,filter_param,filter_param_ulong,is_last);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_VIEW_AddFilterParamUlong : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_VIEW_AddFilterParamBool                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_VIEW_AddFilterParamBool(    _in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XBOOL filter_param_bool,_in_ XBOOL is_last)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_VIEW_AddFilterParamBool ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_VIEW_AddFilterParamBool(cat_handle,filter_param,filter_param_bool,is_last);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_VIEW_AddFilterParamBool(cat_handle,filter_param,filter_param_bool,is_last);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_VIEW_AddFilterParamBool : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_VIEW_RemoveFilterParam                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE cat_handle,_in_ XCATALOG_FILTER_PARAM filter_param,_in_ XBOOL is_last)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_VIEW_RemoveFilterParam ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_VIEW_RemoveFilterParam(cat_handle,filter_param,is_last);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_VIEW_RemoveFilterParam(cat_handle,filter_param,is_last);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_VIEW_RemoveFilterParam : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindByIpProgramLoc                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindByIpProgramLoc(_in_  XCATHANDLE     cat_handle,_in_  XLOCATOR_IP_PROGRAM    *pIp_program,_out_ int              *pNum_items_found,_out_ XPROGHANDLE     *p_prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindByIpProgramLoc ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindByIpProgramLoc(cat_handle,pIp_program,pNum_items_found,p_prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindByIpProgramLoc(cat_handle,pIp_program,pNum_items_found,p_prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindByIpProgramLoc : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_FindByPropSubstring                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindByPropSubstring(_in_ XCATHANDLE     cat_handle,
    _out_ XPROGHANDLE   *p_prog_handle,
     _in_ XCATALOG_PROP prop_num,
    _in_ XUCHAR         *pSub_string,
     _in_ XPROGHANDLE   prev_prog_handle,
     _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS   flags)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindByPropSubstring ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindByPropSubstring(cat_handle,p_prog_handle,prop_num,pSub_string,prev_prog_handle,flags);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindByPropSubstring(cat_handle,p_prog_handle,prop_num,pSub_string,prev_prog_handle,flags);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindByPropSubstring : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindByPropMatchString                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindByPropMatchString(_in_ XCATHANDLE       cat_handle,
    _out_ XPROGHANDLE   *p_prog_handle,
    _out_ XCATALOG_STRING_SEARCH_RESULT *match ,
    _in_ XCATALOG_PROP  prop_num,
    _in_ XUCHAR         *pMatch_string,
     _in_ XPROGHANDLE   prev_prog_handle,
     _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS   flags)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindByPropMatchString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindByPropMatchString(cat_handle,p_prog_handle,match,prop_num,pMatch_string,prev_prog_handle,flags);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindByPropMatchString(cat_handle,p_prog_handle,match,prop_num,pMatch_string,prev_prog_handle,flags);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindByPropMatchString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindRecordingByDest                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindRecordingByDest(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR       *pDest,
        _out_ int            *pNum_items_found,
        _out_ XPROGHANDLE    *p_prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindRecordingByDest ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindRecordingByDest(cat_handle,pDest,pNum_items_found,p_prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindRecordingByDest(cat_handle,pDest,pNum_items_found,p_prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindRecordingByDest : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FindByFileNameAll                           */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FindByFileNameAll(
            _in_  XCATHANDLE     cat_handle,
            _in_  XUCHAR*        pFileName,
            _out_ XULONG         *pNum_items_found,
            _out_ XPROGHANDLE    *pProg_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindByFileNameAll ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindByFileNameAll(cat_handle, pFileName, pNum_items_found, pProg_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindByFileNameAll(cat_handle, pFileName, pNum_items_found, pProg_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindByFileNameAll : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetPropertyInfo                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropertyInfo (
            _in_  XCATHANDLE             cat_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUSHORT *pNum_items,
            _out_ XPROP_TYPE *pProp_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropertyInfo ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropertyInfo(cat_handle,prop_num,pNum_items,pProp_type);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropertyInfo(cat_handle,prop_num,pNum_items,pProp_type);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropertyInfo : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SetPropChar                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropChar(_in_ XCATHANDLE     cat_handle,
                                     _in_ XPROGHANDLE prog_handle,
                                     _in_ XCATALOG_PROP prop_num,
                                     _in_ XUCHAR         val)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropChar ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropChar(cat_handle,prog_handle,prop_num,val);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropChar(cat_handle,prog_handle,prop_num,val);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropChar : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SetPropShort                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropShort(_in_ XCATHANDLE     cat_handle,
                                      _in_ XPROGHANDLE prog_handle,
                                      _in_ XCATALOG_PROP prop_num,
                                      _in_ XUSHORT         val)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropShort ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropShort(cat_handle,prog_handle,prop_num,val);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropShort(cat_handle,prog_handle,prop_num,val);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropShort : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_SetPropLong                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropLong(_in_ XCATHANDLE     cat_handle,
                                      _in_ XPROGHANDLE prog_handle,
                                      _in_ XCATALOG_PROP prop_num,
                                      _in_ XULONG         val)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropLong ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropLong(cat_handle,prog_handle,prop_num,val);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropLong(cat_handle,prog_handle,prop_num,val);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropLong : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SetPropXI64                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropXI64(_in_ XCATHANDLE     cat_handle,
                                     _in_ XPROGHANDLE prog_handle,
                                     _in_ XCATALOG_PROP  prop_num,
                                     _in_ XI64* pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropXI64 ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropXI64(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropXI64(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropXI64 : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetPropChar                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropChar(_in_  XCATHANDLE     cat_handle,
                                     _in_  XPROGHANDLE prog_handle,
                                     _in_  XCATALOG_PROP prop_num,
                                     _out_ XUCHAR         *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropChar ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropChar(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropChar(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropChar : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_GetPropShort                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropShort(_in_  XCATHANDLE     cat_handle,
                                      _in_  XPROGHANDLE prog_handle,
                                      _in_  XCATALOG_PROP prop_num,
                                      _out_ XUSHORT         *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropShort ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropShort(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropShort(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropShort : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetPropLong                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropLong(_in_  XCATHANDLE        cat_handle,
                                      _in_  XPROGHANDLE     prog_handle,
                                      _in_  XCATALOG_PROP   prop_num,
                                      _out_ XULONG          *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropLong ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropLong(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropLong(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropLong : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_GetPropXI64                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetPropXI64 (_in_ XCATHANDLE cat_handle,
                                      _in_ XPROGHANDLE prog_handle,
                                      _in_ XCATALOG_PROP prop_num,
                                      _out_ XI64 *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetPropXI64 ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetPropXI64(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetPropXI64(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetPropXI64 : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_IsPropInitialized                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_IsPropInitialized(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL          *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_IsPropInitialized ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_IsPropInitialized(cat_handle,prog_handle,prop_num,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_IsPropInitialized(cat_handle,prog_handle,prop_num,pVal);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_IsPropInitialized : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_CopyProperties                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_CopyProperties(XCATHANDLE cat_handle,
                                        XPROGHANDLE from_prog_handle,
                                        XPROGHANDLE to_prog_handle,
                                        XCATALOG_COPY_PROP_OPTIONS options)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_CopyProperties ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_CopyProperties(cat_handle,from_prog_handle,to_prog_handle,options);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_CopyProperties(cat_handle,from_prog_handle,to_prog_handle,options);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_CopyProperties : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_RegisterConfirmDeletion                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name  , _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_RegisterConfirmDeletion ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_RegisterConfirmDeletion(callback,cb_name,cb_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_RegisterConfirmDeletion(callback,cb_name,cb_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_RegisterConfirmDeletion : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_UnregisterConfirmDeletion                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_UnregisterConfirmDeletion(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_UnregisterConfirmDeletion ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_UnregisterConfirmDeletion(cb_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_UnregisterConfirmDeletion(cb_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_UnregisterConfirmDeletion : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_ContinueDeletion                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_ContinueDeletion(_in_ XCATHANDLE  cat_handle,
                                          _in_ XPROGHANDLE prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_ContinueDeletion ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_ContinueDeletion(cat_handle,prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_ContinueDeletion(cat_handle,prog_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_ContinueDeletion : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetProgramSizeInPercentage                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetProgramSizeInPercentage (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XUCHAR         *pSize)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetProgramSizeInPercentage ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetProgramSizeInPercentage(cat_handle,prog_handle,pSize);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetProgramSizeInPercentage(cat_handle,prog_handle,pSize);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetProgramSizeInPercentage : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetProgramSize                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetProgramSize (_in_  XCATHANDLE     cat_handle,
                                        _in_  XPROGHANDLE prog_handle,
                                        _out_ XULONG         *pSize)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetProgramSize ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetProgramSize (cat_handle,prog_handle,pSize);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetProgramSize (cat_handle,prog_handle,pSize);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetProgramSize : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetRealDuration                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetRealDuration(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XDURATION      *pReal_duration)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetRealDuration ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetRealDuration(cat_handle,prog_handle,pReal_duration);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetRealDuration(cat_handle,prog_handle,pReal_duration);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetRealDuration : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetNumSamePPVItems                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetNumSamePPVItems (
                    _in_    XCATHANDLE cat_handle,
                    _in_    XPROGHANDLE prog_handle,
                    _out_   XULONG *pNum_items)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetNumSamePPVItems ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetNumSamePPVItems(cat_handle,prog_handle,pNum_items);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetNumSamePPVItems(cat_handle,prog_handle,pNum_items);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetNumSamePPVItems : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SetMultiEventPPV                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetMultiEventPPV (XCATHANDLE cat_handle _in_,
                                           XPROGHANDLE prog_handle _in_,
                                           XDURATION corrected_grace_period _in_)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetMultiEventPPV ", "Entry"));
/*
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetMultiEventPPV(cat_handle,prog_handle,corrected_grace_period);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetMultiEventPPV(cat_handle,prog_handle,corrected_grace_period);
    }
*/
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetMultiEventPPV : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_GetGuardTimeState                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetGuardTimeState (
                    _in_ XCATHANDLE cat_handle,
                    _in_ XPROGHANDLE prog_handle,
                    _out_ XCATALOG_GUARD_TIME *pProgram_guard_time)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetGuardTimeState ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetGuardTimeState(cat_handle,prog_handle,pProgram_guard_time);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetGuardTimeState(cat_handle,prog_handle,pProgram_guard_time);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetGuardTimeState : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_GetSubtotalSizeinKB                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetSubtotalSizeinKB (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _out_ XULONG        *pAggregate_capacity)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetSubtotalSizeinKB ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetSubtotalSizeinKB(cat_handle,prog_handle,pAggregate_capacity);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetSubtotalSizeinKB(cat_handle,prog_handle,pAggregate_capacity);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetSubtotalSizeinKB : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_ApproxedFreeDisk                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_ApproxedFreeDisk (
            _in_  XCATHANDLE cat_handle,
            _in_  XBOOL      addDeleted,
            _in_  XBOOL      removeBooked,
            _out_ XULONG     *pSize)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_ApproxedFreeDisk ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_ApproxedFreeDisk(cat_handle,addDeleted,removeBooked,pSize);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_ApproxedFreeDisk(cat_handle,addDeleted,removeBooked,pSize);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_ApproxedFreeDisk : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_GetLastCopyIndex                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_GetLastCopyIndex (
                _in_  XCATHANDLE cat_handle,
                _out_ XUCHAR     *pLastIndex)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_GetLastCopyIndex ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_GetLastCopyIndex(cat_handle,pLastIndex);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_GetLastCopyIndex(cat_handle,pLastIndex);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_GetLastCopyIndex : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_CreateTestRecordings                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_CreateTestRecordings(XCATHANDLE cat_handle,
                                              XUCHAR *event_prefix ,
                                              XUCHAR *file_prefix  ,
                                              XULONG *num_records  ,
                                              XULONG *recording_size,
                                              XULONG quota_type,
                                              XULONG file_type,
                                              XEVENT_STATUS event_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_CreateTestRecordings ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_CreateTestRecordings(cat_handle,event_prefix,file_prefix,num_records,recording_size,quota_type,file_type,event_status);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_CreateTestRecordings(cat_handle,event_prefix,file_prefix,num_records,recording_size,quota_type,file_type,event_status);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_CreateTestRecordings : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SkipPointGetNum                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SkipPointGetNum(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XULONG         *pNumPoints)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SkipPointGetNum ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SkipPointGetNum(cat_handle,prog_handle,pNumPoints);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SkipPointGetNum(cat_handle,prog_handle,pNumPoints);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SkipPointGetNum : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SkipPointGet                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SkipPointGet(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XULONG         item_index,
            _out_ XDURATION     *pDuration )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SkipPointGet ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SkipPointGet(cat_handle,prog_handle,item_index,pDuration);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SkipPointGet(cat_handle,prog_handle,item_index,pDuration);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SkipPointGet : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SkipPointRemove                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SkipPointRemove(_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XULONG         item_index)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SkipPointRemove ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SkipPointRemove(cat_handle,prog_handle,item_index);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SkipPointRemove(cat_handle,prog_handle,item_index);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SkipPointRemove : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_SkipPointAdd                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SkipPointAdd(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XDURATION      current)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SkipPointAdd ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SkipPointAdd(cat_handle,prog_handle,current);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SkipPointAdd(cat_handle,prog_handle,current);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SkipPointAdd : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SkipPointGetNext                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SkipPointGetNext(
        _in_ XCATHANDLE      cat_handle,
        _in_  XPROGHANDLE prog_handle,
        _in_  XDURATION      current,
        _out_ XDURATION      *pOffset ,
        _out_ XLONG          *pPoint_index )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SkipPointGetNext ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SkipPointGetNext(cat_handle,prog_handle,current,pOffset,pPoint_index);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SkipPointGetNext(cat_handle,prog_handle,current,pOffset,pPoint_index);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SkipPointGetNext : ",
        "Return Status = %u", xstatus));

    return xstatus;
}



/*********************************************************************/
/* Function: DVR_CATALOG_SkipPointGetPrevious                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SkipPointGetPrevious(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset,
            _out_ XLONG          *pPoint_index)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SkipPointGetPrevious ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SkipPointGetPrevious(cat_handle,prog_handle,current,pOffset,pPoint_index);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SkipPointGetPrevious(cat_handle,prog_handle,current,pOffset,pPoint_index);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SkipPointGetPrevious : ",
        "Return Status = %u", xstatus));

    return xstatus;
}



XSTATUS DVR_CATALOG_IsCACompatible(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XBOOL          *is_compatible )
{
        XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_IsCACompatible ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_IsCACompatible(cat_handle,prog_handle,is_compatible);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_IsCACompatible(cat_handle,prog_handle,is_compatible);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_IsCACompatible : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

XSTATUS DVR_CATALOG_FindAllTranscodeBookings(
    _in_  XCATHANDLE  cat_handle,
    _in_  XPROGHANDLE prog_handle,
    _out_ int         *pNum_items_found,
    _out_ XPROGHANDLE *pProg_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FindAllTranscodeBookings ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FindAllTranscodeBookings(cat_handle,prog_handle,
            pNum_items_found, pProg_handle);
    }
    else if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FindAllTranscodeBookings(cat_handle,prog_handle,
            pNum_items_found, pProg_handle);
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FindAllTranscodeBookings : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/************************************************************************************
* @End }
************************************************************************************/


/************************************************************************************
*The following APIs will use both XTV as well as PSC Lite in PVR Mode but only PSC in LIVE mode
* @Start{
************************************************************************************/

/*********************************************************************/
/* Function: DVR_CATALOG_Open                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_Open( _in_out_ XCATHANDLE *pCat_handle,_in_ const XUCHAR *cat_name)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE psc_cat_handle = XCATHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_Open ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_Open(pCat_handle,cat_name);
        if((xstatus == XSTATUS_OK)&&(strcmp((char *)cat_name,(char *)XTV_SIM_CATALOG_GENERAL) == 0))
        {
            f_psc_general_catalog_handle = *pCat_handle;
        }
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_Open(pCat_handle,cat_name);
        if((xstatus == XSTATUS_OK)&&(strcmp((char *)cat_name,(char *)XTV_SIM_CATALOG_GENERAL) == 0))
        {
            f_xtv_general_catalog_handle = *pCat_handle;
            /* The below code will be required for conventional PVR boxes if reminders have to be booked in NVRAM*/
            /* this is being used only for testing on PVR boxes*/
            if(f_psc_general_catalog_handle == XCATHANDLE_ILLEGAL)
            {
                if(XSTATUS_OK == PCATALOG_Open(&psc_cat_handle,cat_name))
                {
                    f_psc_general_catalog_handle = psc_cat_handle;
                }
            }
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_Open : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_Close                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_Close ( _in_ XCATHANDLE cat_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_Close ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_Close (cat_handle);
        if((f_psc_general_catalog_handle == cat_handle)&&(xstatus == XSTATUS_OK))
        {
            f_psc_general_catalog_handle = XCATHANDLE_ILLEGAL;
        }
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_Close (cat_handle);
        if((f_xtv_general_catalog_handle == cat_handle)&&(xstatus == XSTATUS_OK))
        {
            f_xtv_general_catalog_handle = XCATHANDLE_ILLEGAL;
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_Close : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_FilterSortType                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FilterSortType(_in_ XCATHANDLE cat_handle, _in_ XFILTER_FUNC_TYPE filter_type,_in_ XSORT_FUNC_TYPE   sort_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FilterSortType ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_FilterSortType(cat_handle,filter_type,sort_type);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FilterSortType(cat_handle,filter_type,sort_type);
        /* The below code will be required for conventional PVR boxes if reminders have to be booked in NVRAM*/
        /* this is being used only for testing on PVR boxes*/
        if((f_xtv_general_catalog_handle == cat_handle)&&(xstatus == XSTATUS_OK)
            &&(f_psc_general_catalog_handle != XCATHANDLE_ILLEGAL))
        {
            PCATALOG_FilterSortType(f_psc_general_catalog_handle,filter_type,sort_type);;
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FilterSortType : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_AddItem                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_AddItem(_in_ XCATHANDLE cat_handle, _out_ XPROGHANDLE* p_prog_handle, _in_ XLOCATOR_EVENT* x_event_ref, _in_ XTIME* pTime, _in_  XDURATION duration,_in_ XBOOKING_STRATEGY strategy,_in_ UBYTE ppv_nvram_slot_num)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = 0;
    XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_AddItem ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        if(strategy == F_XBOOKING_STRATEGY_REMIND)
        {
            xstatus = PCATALOG_AddItem(cat_handle,p_prog_handle,x_event_ref,pTime,duration,strategy,ppv_nvram_slot_num);
        }
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_AddItem(cat_handle,p_prog_handle,x_event_ref,pTime,duration,strategy);

        /* If the Event is added with XTV, add it with PSCLite as well */
        if((xstatus == XSTATUS_OK)&&(strategy==F_XBOOKING_STRATEGY_REMIND))
        {
            XCATALOG_GetPropNumber(cat_handle,*p_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            PCATALOG_AddItem(f_psc_general_catalog_handle,&psc_prog_handle,x_event_ref,pTime,duration,strategy,ppv_nvram_slot_num);
            if(psc_prog_handle > 0 && psc_prog_handle <= EPGE_NV_NUM_ALLOWED_BOOKINGS)
            {
                AddEventToXTVProgIDList(psc_prog_handle,xtv_prog_id);
            }
        }
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_AddItem : ", "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_AddTranscodeItem                            */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_AddTranscodeItem(_in_ XCATHANDLE cat_handle,_in_ XULONG  source_prog_id,
    _in_ XULONG transcode_profile_id, _out_ XPROGHANDLE* pProg_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "DVR_CATALOG_AddTranscodeItem ", "ENTRY"));

#ifdef FEATURE_SYNC_AND_GO
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        /* Transcode feature is not supported for DVRWRAP_MODE_LIVE*/
    }
    else if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_AddTranscodeItem(cat_handle, source_prog_id, transcode_profile_id, pProg_handle);
    }
#endif /*  FEATURE_SYNC_AND_GO */

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,"DVR_CATALOG_AddTranscodeItem : Return Status = %u",xstatus));


    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_FinishProcess                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_FinishProcess (_in_ XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XBOOL do_commit)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = 0;
    XPROGHANDLE psc_prog_handle = XPROGHANDLE_ILLEGAL;
    XLOCATOR_EVENT event_ref = {0};
    XDATA pdata = {0};
    XTIME start_time = {0};
    XBOOL is_remind = XFALSE;
    USHORT nvram_slot = NVRAM_ILLEGAL_SLOT_NUMBER;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_FinishProcess ", "Entry"));
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
        "prog_handle = %u, do_commit = %u", prog_handle, do_commit));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus =PCATALOG_FinishProcess(cat_handle,prog_handle,do_commit);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_FinishProcess(cat_handle,prog_handle,do_commit);

        if(xstatus == XSTATUS_OK)
        {
            XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                "XCATALOG_GetPropNumber xtv_prog_id = %lu", xtv_prog_id));

            GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                "GetPSCProgHandlefromXTVProgID psc_prog_handle = %u", psc_prog_handle));

            /*psc_prog handle found */
            if(psc_prog_handle != XPROGHANDLE_ILLEGAL)
            {
                /* This event was found in XTV ProgID List.
                This could only happen if a Remind Booking was done for this event */

                /*Check if it is still a Reminder Booking with XTV */
                xstatus = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                    "XCATALOG_GetPropBool xstatus = %u, is_remind = %u",xstatus, is_remind));

                if(xstatus == XSTATUS_OK)
                {
                    if(is_remind == XTRUE)
                    {
                        /* NORMAL REMIND BOOKING */

                        /*Commit it with PSCLite as well */
                        PCATALOG_FinishProcess(f_psc_general_catalog_handle,psc_prog_handle,do_commit);
                    }

                    else
                    {
                        /* CHANGE STRATEGY : REMIND -> RECORD */
                        HandleBookingUpgrade(f_psc_general_catalog_handle, psc_prog_handle, xtv_prog_id);
                    }
                }
            }
            else /*If psc_prog handle was not found this means that this event is only present in XTV*/
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                    "psc_prog handle was not found this means that this event is only present in XTV"));

                /* Fetch event reference from XTV and search event in PSCLite */
                pdata.data = (XUCHAR*)(&event_ref);
                pdata.length = sizeof (XLOCATOR_EVENT);
                xstatus = XCATALOG_GetPropData(cat_handle, prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT, &pdata);
                xstatus |= XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));

                if(xstatus == XSTATUS_OK)
                {
                    xstatus = PCATALOG_FindByRef(f_psc_general_catalog_handle, &psc_prog_handle, &event_ref, &start_time);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                        "PCATALOG_FindByRef: xstatus = %u, psc_prog_handle = %u",xstatus, psc_prog_handle));

                    if(psc_prog_handle!=XPROGHANDLE_ILLEGAL)
                    {
                        /* CHANGE STRATEGY : REMIND -> RECORD (XTVProgID Changed) */

                        /* Event found in PSCLite.
                        It could not be found in XTV Prog ID List because its XTV ProgID got changed while changing the startegy.
                        Hence delete it from PSCLite as well as XTV ProgID List*/
                        HandleBookingUpgrade(f_psc_general_catalog_handle, psc_prog_handle, xtv_prog_id);
                    }
                    else if(xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
                    {

                        /* This event was never added to PSCLite as well as XTV ProgID List.
                        This could only happen if a Record Booking was done for this event */

                        xstatus = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                            "XCATALOG_GetPropBool xstatus = %u, is_remind = %u",xstatus, is_remind));

                        if(is_remind == XTRUE)
                        {
                            /* CHANGE STRATEGY : RECORD -> REMIND */
                            nvram_slot = GetHiddenBookingNVRAMSlotFromEventRef(&event_ref);
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                                "GetHiddenBookingNVRAMSlotFromEventRef: nvram_slot = %u",nvram_slot));

                            /* If valid nvram_slot is available update event at
                            the same nvram slot else add it as a fresh entry to PSCLite*/
                            CopyEvent(&psc_prog_handle, prog_handle, event_ref, start_time, COPY_FROM_XTV_TO_PSCLITE, nvram_slot);

                            /* Add the event to XTV Program ID List */
                            AddEventToXTVProgIDList(psc_prog_handle,xtv_prog_id);
                        }
                        else
                        {
                            /* NORMAL RECORD BOOKING */
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVR_CATALOG_FinishProcess: ",
                                "NORMAL RECORD BOOKING"));
                        }
                    }
                    xstatus = XSTATUS_OK;
                }
            }
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_FinishProcess : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_CommitDeleteItem                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_CommitDeleteItem(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = 0;
    XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_CommitDeleteItem ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_CommitDeleteItem(cat_handle,prog_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_CommitDeleteItem(cat_handle,prog_handle);

        /* If the Event is deleted from XTV, delete it from PSCLite as well */
        if(xstatus == XSTATUS_OK)
        {
            XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
            PCATALOG_CommitDeleteItem(f_psc_general_catalog_handle,psc_prog_handle);
            DeleteEventFromXTVProgIDList(psc_prog_handle, xtv_prog_id);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_CommitDeleteItem : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_DeleteAll                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_DeleteAll (_in_ XCATHANDLE cat_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_DeleteAll ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_DeleteAll(cat_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
#ifndef EPGE_DELETE_REMINDER_ON_FACTORY_RESET
        xstatus = XCATALOG_DeleteAll(cat_handle);
#endif
        if(cat_handle == f_xtv_general_catalog_handle)
        {
            xstatus |= PCATALOG_DeleteAll(f_psc_general_catalog_handle);
            InitialiseXTVProgIDList();
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_DeleteAll : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVR_CATALOG_SetPropData                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropData(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_out_ XCDATA *pData)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = 0;
    XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropData(cat_handle,prog_handle,prop_num,(XDATA*)pData);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropData(cat_handle,prog_handle,prop_num,pData);

        /* If the Event property is set to XTV, set it to PSCLite as well */
        if(xstatus == XSTATUS_OK)
        {
            XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
            PCATALOG_SetPropData(f_psc_general_catalog_handle,psc_prog_handle,prop_num,(XDATA*)pData);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SetPropString                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropString( _in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP  prop_num,_in_ XUCHAR *str)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = 0;
    XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropString(cat_handle,prog_handle,prop_num,str);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropString(cat_handle,prog_handle,prop_num,str);

        /* If the Event property is set to XTV, set it to PSCLite as well */
        if(xstatus == XSTATUS_OK)
        {
            XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
            PCATALOG_SetPropString(f_psc_general_catalog_handle,psc_prog_handle,prop_num,str);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SetPropNumber                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropNumber(_in_ XCATHANDLE     cat_handle,_in_ XPROGHANDLE prog_handle,_in_ XCATALOG_PROP prop_num,_in_ XULONG val)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = 0;
    XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropNumber ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropNumber(cat_handle,prog_handle,prop_num,val);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropNumber(cat_handle,prog_handle,prop_num,val);

        /* If the Event property is set to XTV, set it to PSCLite as well */
        if(xstatus == XSTATUS_OK)
        {
            XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
            PCATALOG_SetPropNumber(f_psc_general_catalog_handle,psc_prog_handle,prop_num,val);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropNumber : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*********************************************************************/
/* Function: DVR_CATALOG_SetPropBool                         */
/*                                                                   */
/* Description:                                                      */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVR_CATALOG_SetPropBool (_in_  XCATHANDLE cat_handle,_in_ XPROGHANDLE prog_handle,_in_  XCATALOG_PROP prop_num,_in_  XBOOL val)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG xtv_prog_id = 0;
    XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_CATALOG_SetPropBool ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        xstatus = PCATALOG_SetPropBool(cat_handle,prog_handle,prop_num,val);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XCATALOG_SetPropBool(cat_handle,prog_handle,prop_num,val);

        /* If the Event property is set to XTV, set it to PSCLite as well */
        if(xstatus == XSTATUS_OK)
        {
            XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xtv_prog_id);
            GetPSCProgHandlefromXTVProgID(xtv_prog_id,&psc_prog_handle);
            PCATALOG_SetPropBool(f_psc_general_catalog_handle,psc_prog_handle,prop_num,val);
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_CATALOG_SetPropBool : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/************************************************************************************
* @End }
************************************************************************************/

/**************************FUNCTIONS INTERNAL TO DVRWRAPPER*****************************/

/*********************************************************************/
/* Function: DVRWRAP_DeleteJobFromPCatalog                         */
/*                                                                   */
/* Description:  Deletes Jobs opted for conflict resolution in PVR Mode */
/*                    Also see DVR_RCM_CommitResolution                        */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVRWRAP_DeleteJobFromPCatalog(XPROGRAM_ID job_prog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT psc_prog_handle = XPROGHANDLE_ILLEGAL;


    GetPSCProgHandlefromXTVProgID(job_prog_id,&psc_prog_handle);
    xstatus = PCATALOG_CommitDeleteItem(f_psc_general_catalog_handle,psc_prog_handle);
    DeleteEventFromXTVProgIDList(psc_prog_handle, job_prog_id);

    return xstatus;
}

#ifdef ENABLE_EMD_SUPPORT
/* Stubbed - Xcatalog to Pcatalog synchronisation as it is being handled in data_provider */
/* This stub can be removed once LPS cleanup will be done with respect to data_provider changes */
XSTATUS DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog(void)
{
    return XSTATUS_OK;
}

/* Stubbed - Pcatalog to Xcatalog synchronisation as it is being handled in data_provider */
/* This stub can be removed once LPS cleanup will be done with respect to data_provider changes */
XSTATUS DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog(void)
{
    return XSTATUS_OK;
}

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
/*ULIVE01496613  Reminders not retained when s/w upgrade is done from 201.1 [cold-plug] to IR.20.04 [hot-plug]
  The below functionality is for copying the reminders from XCatalog to PCatalog for Dogan, as they are migrating
  from PVR TO DVRLITE because of the boxes with cold plug-in of Hard disk in the field*/
XSTATUS DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog(void)
{
    /* With EMD support, this special synchronisation not supported */
    return XSTATUS_ERROR;
}
#endif /* ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION */
#else /* !ENABLE_EMD_SUPPORT */
/*********************************************************************/
/* Function: DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog                         */
/*                                                                   */
/* Description:  Books All those events with XTV which were booked during LIVE Mode */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XPROGHANDLE p_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE x_prog_handle = XPROGHANDLE_ILLEGAL;
    XLOCATOR_EVENT x_event_ref = {0};
    XLOCATOR_EVENT p_event_ref = {0};
    XULONG p_num_entries = 0;
    XULONG x_num_entries = 0;
    XUSHORT cat_index = 0;
    XDATA pdata = {0};
    XTIME start_time ={0};
    XPROGRAM_ID xprog_id = XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID pprog_id = XPROGRAM_ID_ILLEGAL;
    XBOOL is_commited = XFALSE;
    XBOOL is_remind = XFALSE;
    XPROGRAM_ID cancelled_prog_id_list[EPGE_NV_NUM_ALLOWED_BOOKINGS] = {XPROGRAM_ID_ILLEGAL};
    XUSHORT cancelled_list_index = 0;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ", "Entry"));

    /* Delete the Obsoletes from XTV */
    /* Iterate through all remind bookings present in XCATALOG and delete them if not found in PCATALOG */
    /* This will be done if any reminder bookings were deleted while XCATALOG was not present */
    xstatus = XCATALOG_GetNumItems(f_xtv_general_catalog_handle, &x_num_entries);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
        "XCATALOG_GetNumItems xstatus[%d] x_num_entries[%u]", xstatus, x_num_entries));
    if (xstatus ==XSTATUS_OK)
    {
        for (cat_index=0,cancelled_list_index = 0;cat_index<x_num_entries;cat_index++)
        {
            /*Get Program handle of the next event in XCATALOG */
            if (cat_index==0)
            {
                xstatus = XCATALOG_FindFirstType(f_xtv_general_catalog_handle,E_XSORT_TIME, &x_prog_handle);
            }
            else
            {
                xstatus = XCATALOG_FindNextType(f_xtv_general_catalog_handle,E_XSORT_TIME, x_prog_handle, &x_prog_handle);
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                "XCATALOG Prog.Handle: Index[%d] xstatus[%d] x_prog_handle[%d]", cat_index, xstatus, x_prog_handle));

            xstatus |= XCATALOG_GetPropBool(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                "XCATALOG_GetPropBool xstatus[%d] is_remind[%d]", xstatus, is_remind));

            /* Check if the booking is a reminder booking */
            if((xstatus == XSTATUS_OK)&&(is_remind == XTRUE))
            {
                /* Fetch Event Info from XCATALOG */
                pdata.data = (XUCHAR*)(&p_event_ref);
                pdata.length = sizeof(XLOCATOR_EVENT);
                xstatus |= XCATALOG_GetPropData(f_xtv_general_catalog_handle, x_prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT, &pdata);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                    "XCATALOG_GetPropData xstatus[%d] p_event_ref.tag[%d]", xstatus, p_event_ref.tag));

                xstatus |= XCATALOG_GetPropNumber(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                    "XCATALOG_GetPropNumber xstatus[%d] start time[%u]", xstatus, start_time.time));

                if(xstatus == XSTATUS_OK)
                {
                    /* Search event in PCATALOG */
                    xstatus = PCATALOG_FindByRef(f_psc_general_catalog_handle, &p_prog_handle, &p_event_ref, &start_time);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                        "PCATALOG_FindByRef xstatus[%d] p_prog_handle[%d]", xstatus, p_prog_handle));
                    /* If the event is not found in PCATALOG, Add it to cancelled_prog_id_list*/
                    if(xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
                    {
                        xstatus = XCATALOG_GetPropNumber(f_xtv_general_catalog_handle,x_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xprog_id);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                            "XCATALOG_GetPropNumber xstatus[%d] xprog_id[%u]", xstatus, xprog_id));
                        if(xstatus == XSTATUS_OK)
                        {
                            cancelled_prog_id_list[cancelled_list_index] = xprog_id;
                            cancelled_list_index++;
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                                "Added the xprog_id[%d] in tobe deleted list", xprog_id));
                        }
                    }
                }
            }
        }

        /*Delete all events added to cancelled_prog_id_list*/
        while(cancelled_list_index > 0)
        {
            cancelled_list_index--;
            xstatus = XCATALOG_FindById(f_xtv_general_catalog_handle, &x_prog_handle, cancelled_prog_id_list[cancelled_list_index]);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                "XCATALOG_FindById xstatus[%d] xprog_id[%d] x_prog_handle[%d]",
                       xstatus, cancelled_prog_id_list[cancelled_list_index], x_prog_handle));
            if((xstatus == XSTATUS_OK)&&(x_prog_handle != XPROGHANDLE_ILLEGAL))
            {
                xstatus = XCATALOG_CommitDeleteItem(f_xtv_general_catalog_handle, x_prog_handle);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                    "XCATALOG_CommitDeleteItem xstatus[%d] x_prog_handle[%d]", xstatus, x_prog_handle));
            }
        }
    }


    /* Add the new to XTV */
    /* Iterate through all bookings present in PCATALOG and book them with XCATALOG in case not present */
    InitialiseXTVProgIDList();
    xstatus = PCATALOG_GetNumItems(f_psc_general_catalog_handle, &p_num_entries);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
            "PCATALOG_GetNumItems xstatus[%d] p_num_entries[%u]", xstatus, p_num_entries));
    if (xstatus ==XSTATUS_OK)
    {
        for (cat_index=0;cat_index<p_num_entries;cat_index++)
        {
            /*Get Program handle of the next event in PCATALOG */
            if (cat_index==0)
            {
                xstatus = PCATALOG_FindFirstType(f_psc_general_catalog_handle,E_XSORT_TIME, &p_prog_handle);
            }
            else
            {
                xstatus = PCATALOG_FindNextType(f_psc_general_catalog_handle,E_XSORT_TIME, p_prog_handle, &p_prog_handle);
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                "PCATALOG Prog.Handle: Index[%d] xstatus[%d] p_prog_handle[%d]", cat_index, xstatus, p_prog_handle));

            xstatus |= PCATALOG_GetPropBool(f_psc_general_catalog_handle, p_prog_handle, E_XCATALOG_PROP_TEMP, &is_commited);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                "PCATALOG_GetPropBool xstatus[%d] is_commited[%d]", xstatus, is_commited));

            if(is_commited == XTRUE)
            {
                /* Fetch Event Info from PCATALOG */
                pdata.data = (XUCHAR*)(&x_event_ref);
                xstatus |= PCATALOG_GetPropData(f_psc_general_catalog_handle, p_prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT, &pdata);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                    "PCATALOG_GetPropData xstatus[%d] p_event_ref.tag[%d]", xstatus, p_event_ref.tag));

                xstatus |= PCATALOG_GetPropNumber(f_psc_general_catalog_handle, p_prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                    "PCATALOG_GetPropNumber xstatus[%d] start time[%u]", xstatus, start_time.time));
                if(xstatus == XSTATUS_OK)
                {
                    /* Search event in XCATALOG */
                    xstatus = XCATALOG_FindByRef(f_xtv_general_catalog_handle, &x_prog_handle, &x_event_ref, &start_time);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                        "XCATALOG_FindByRef xstatus[%d] x_prog_handle[%d]", xstatus, x_prog_handle));

                    /* If the event is not found in XCATALOG, add it to XCATALOG */
                    if(xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
                    {
                        xstatus = CopyEvent(&x_prog_handle, p_prog_handle, x_event_ref, start_time,COPY_FROM_PSCLITE_TO_XTV, NVRAM_ILLEGAL_SLOT_NUMBER);
                    }

                    if(xstatus == XSTATUS_OK)
                    {
                        /* Get XTV Prog ID from XTV Prog Handle */
                        xstatus = XCATALOG_GetPropNumber(f_xtv_general_catalog_handle,x_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xprog_id);

                        /* Get PCATALOG Prog ID from PCATALOG Prog Handle */
                        xstatus |= PCATALOG_GetPropNumber(f_psc_general_catalog_handle,p_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &pprog_id);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                            "Prog Id: xstatus[%d] XCATALOG[%d] PCATALOG[%d]", xstatus, xprog_id, pprog_id));

                        /* Add the event to XTV Program ID List */
                        AddEventToXTVProgIDList(p_prog_handle,xprog_id);

                        /*
                         * Change in the prog_id should be synchronized with XTV
                         * Service module.
                         */
                        if ((xstatus == XSTATUS_OK) && (pprog_id != xprog_id))
                        {
                            LPSXCTLGSER_HandleSynchronization(pprog_id, xprog_id);
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                                "LPSXCTLGSER_HandleSynchronization called"));
                        }
                    }
                }
            }
            else
            {
                /* Delete the non Commited events from PCATALOG */
                xstatus = PCATALOG_CommitDeleteItem(f_psc_general_catalog_handle, p_prog_handle);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog ",
                    "PCATALOG_CommitDeleteItem xstatus[%d]", xstatus, p_prog_handle));
                if(xstatus==XSTATUS_OK)
                {
                    cat_index--;
                    p_num_entries--;
                }
            }
        }
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVRWRAP_CATALOG_SynchroniseXCatalogWithPCatalog : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*********************************************************************/
/* Function: DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog         */
/*                                                                   */
/* Description: Sync All those events with PSCLite which were        */
/*              booked during PVR Mode. Currently the                */
/*              synchronization handled for Auto tune reminders.     */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
XSTATUS DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog(void)
{
    XSTATUS         xstatus         = XSTATUS_ERROR;
    XPROGHANDLE     p_prog_handle   = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE     x_prog_handle   = XPROGHANDLE_ILLEGAL;
    XLOCATOR_EVENT  p_event_ref     = {0};
    XULONG          x_num_entries   = 0;
    XUSHORT         cat_index       = 0;
    XDATA           pdata           = {0};
    XTIME           start_time      = {0};
    XPROGRAM_ID     xprog_id        = XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID     pprog_id        = XPROGRAM_ID_ILLEGAL;
    XBOOL           is_remind       = XFALSE;
    XCATHANDLE      xcat_handle     = XCATHANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog ", "Entry"));

    /* Open the xtv catalog to get the prog_id */
    if (f_xtv_general_catalog_handle == XCATHANDLE_ILLEGAL)
    {
        xstatus = XCATALOG_Open(&xcat_handle, (const XUCHAR *)XTV_SIM_CATALOG_GENERAL);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
            "XCATALOG_Open xstatus[%d] xcat_handle[%u]", xstatus, xcat_handle));
        if (xstatus == XSTATUS_OK)
        {
            f_xtv_general_catalog_handle = xcat_handle;
        }
    }

    xstatus = XCATALOG_GetNumItems(f_xtv_general_catalog_handle, &x_num_entries);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
        "XCATALOG_GetNumItems xstatus[%d] x_num_entries[%u]", xstatus, x_num_entries));

    if (xstatus == XSTATUS_OK)
    {
        for (cat_index = 0; cat_index < x_num_entries; cat_index++)
        {
            /* Get Program handle of the next event in XCATALOG */
            if (cat_index == 0)
            {
                xstatus = XCATALOG_FindFirstType(f_xtv_general_catalog_handle,E_XSORT_TIME, &x_prog_handle);
            }
            else
            {
                xstatus = XCATALOG_FindNextType(f_xtv_general_catalog_handle,E_XSORT_TIME, x_prog_handle, &x_prog_handle);
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
                "XCATALOG Prog.Handle: Index[%d] xstatus[%d] x_prog_handle[%d]", cat_index, xstatus, x_prog_handle));

            xstatus |= XCATALOG_GetPropBool(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
                "XCATALOG_GetPropBool xstatus[%d] is_remind[%d]", xstatus, is_remind));

            /* Proceed for only if the booking is a reminder */
            if ((xstatus == XSTATUS_OK)&&(is_remind == XTRUE))
            {
                /* Fetch Event Info from XCATALOG */
                pdata.data = (XUCHAR*)(&p_event_ref);
                pdata.length = sizeof(XLOCATOR_EVENT);
                xstatus = XCATALOG_GetPropData(f_xtv_general_catalog_handle, x_prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT, &pdata);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
                    "XCATALOG_GetPropData xstatus[%d] p_event_ref.tag[%d]", xstatus, p_event_ref.tag));

                xstatus |= XCATALOG_GetPropNumber(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
                    "XCATALOG_GetPropNumber xstatus[%d] start time[%u]", xstatus, start_time.time));

                if (xstatus == XSTATUS_OK)
                {
                    /* Search event in PCATALOG */
                    xstatus = PCATALOG_FindByRef(f_psc_general_catalog_handle, &p_prog_handle, &p_event_ref, &start_time);
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
                        "PCATALOG_FindByRef xstatus[%d] p_prog_handle[%d]", xstatus, p_prog_handle));
                    if ((xstatus == XSTATUS_OK) && (p_prog_handle != XPROGHANDLE_ILLEGAL))
                    {
                        xstatus = XCATALOG_GetPropNumber(f_xtv_general_catalog_handle,x_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xprog_id);
                        xstatus |= PCATALOG_GetPropNumber(f_psc_general_catalog_handle, p_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &pprog_id);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
                            "Prog Id: xstatus[%d] XCATALOG[%d] PCATALOG[%d]", xstatus, xprog_id, pprog_id));
                        /*
                         * Mode is changing from PVR to Zapper. So, need to sync
                         * the prog_id from XTV to PSCLite.
                         */
                        if ((xstatus == XSTATUS_OK) && (pprog_id != xprog_id))
                        {
                            LPSXCTLGSER_HandleSynchronization(xprog_id, pprog_id);
                            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
                                "LPSXCTLGSER_HandleSynchronization called"));
                        }
                    }
                }
            }
        }
    }

    /* Close the XTV catalog once the synchronization process completed */
    if(xcat_handle != XCATHANDLE_ILLEGAL)
    {
        xstatus = XCATALOG_Close(xcat_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog :",
            "XCATALOG_Close xstatus[%d]", xstatus));
        f_xtv_general_catalog_handle = XCATHANDLE_ILLEGAL;
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVRWRAP_CATALOG_SynchronisePCatalogWithXCatalog : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

#ifdef ENGINE_PVR_TO_DVRLITE_STACK_MIGRATION
/*ULIVE01496613  Reminders not retained when s/w upgrade is done from 201.1 [cold-plug] to IR.20.04 [hot-plug]
  The below functionality is for copying the reminders from XCatalog to PCatalog for Dogan, as they are migrating
  from PVR TO DVRLITE because of the boxes with cold plug-in of Hard disk in the field*/
XSTATUS DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog(void)
{
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    XPROGHANDLE     p_prog_handle           = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE     x_prog_handle           = XPROGHANDLE_ILLEGAL;
    XLOCATOR_EVENT  p_event_ref             = {0};
    XULONG          x_num_entries           = 0;
    XUSHORT         cat_index               = 0;
    XDATA           pdata                   = {0};
    XTIME           start_time              = {0};
    XPROGRAM_ID     xprog_id                = XPROGRAM_ID_ILLEGAL;
    XBOOL           is_remind               = XFALSE;
    ULONG           ppv_slot                = INVALID_CARD_SLOT_NUMBER;
    NVRAM_CARD_SLOT_PPVDATA   card_data     = {0};
    USHORT          loop_index              = 0;
    STATUS          status                  = ERROR;
    ULONG           current_time            = 0;
    XULONG          duration                = 0;
    NDS_TIME        nds_start_time          = {0};
    BOOLEAN         is_event_expired        = TRUE;
    XBOOL           is_ippv                 = TRUE;
    BOOLEAN         is_any_reminder_accepted= FALSE;
    XULONG          reminder_prop_value     = 0;
    UBYTE           nvram_index             = NVRAM_ILLEGAL_SLOT_NUMBER;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog ", "Entry"));

    xstatus = XCATALOG_GetNumItems(f_xtv_general_catalog_handle, &x_num_entries);
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG_GetNumItems xstatus[%d] x_num_entries[%u]", xstatus, x_num_entries));

    if (xstatus == XSTATUS_OK)
    {
        for (cat_index = 0; cat_index < x_num_entries; cat_index++)
        {
            if (cat_index == 0)
            {
                xstatus = XCATALOG_FindFirstType(f_xtv_general_catalog_handle,E_XSORT_TIME, &x_prog_handle);
            }
            else
            {
                xstatus = XCATALOG_FindNextType(f_xtv_general_catalog_handle,E_XSORT_TIME, x_prog_handle, &x_prog_handle);
            }
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG Prog.Handle: Index[%d] xstatus[%d] x_prog_handle[%d]", cat_index, xstatus, x_prog_handle));
            xstatus |= XCATALOG_GetPropBool(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, &is_remind);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG_GetPropBool xstatus[%d] is_remind[%d]", xstatus, is_remind));
            if ((xstatus == XSTATUS_OK)&&(is_remind == XTRUE))
            {
                pdata.data = (XUCHAR*)(&p_event_ref);
                pdata.length = sizeof(XLOCATOR_EVENT);
                xstatus |= XCATALOG_GetPropData(f_xtv_general_catalog_handle, x_prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT, &pdata);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG_GetPropData xstatus[%d] p_event_ref.tag[%d]", xstatus, p_event_ref.tag));
                xstatus |= XCATALOG_GetPropNumber(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG_GetPropNumber xstatus[%d] start time[%u]", xstatus, start_time.time));
                xstatus |= XCATALOG_GetPropNumber(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_PURCHASE_TAG,&ppv_slot);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG_GetPropNumber xstatus[%d] ppv_slot[%u]",xstatus,ppv_slot));
                xstatus |= XCATALOG_GetPropBool(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_IPPV, &is_ippv);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG_GetPropBool xstatus[%d] is_ippv[%u]",xstatus,is_ippv));
                xstatus |= XCATALOG_GetPropNumber(f_xtv_general_catalog_handle, x_prog_handle, E_XCATALOG_PROP_DURATION, &duration);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","XCATALOG_GetPropNumber xstatus[%d] duration[%u]",xstatus,duration));

                if (xstatus == XSTATUS_OK)
                {
                    status = APIAnsiTimeTypeToNdsTime(&(start_time.time),&nds_start_time);
                    is_event_expired = LPS_UTIL_IsEventExpired(&nds_start_time,(duration/1000));
                }
                if ((status == OK) && (is_event_expired == FALSE))
                {
                    nvram_index = NVRAM_ILLEGAL_SLOT_NUMBER;
                    if (is_ippv == TRUE)
                    {
                        status = LPS_UTIL_GetCurrentUTCTimeAsLong(&current_time);
                        for (loop_index = FIRST_NVRAM_PPV_SLOT;(loop_index-FIRST_NVRAM_PPV_SLOT)< EPGE_NV_NUM_BOOKED_PROGRAMS_HISTORY;loop_index++)
                        {
                            status = STORAGE_API_GetCardPPVData(&card_data, (loop_index - FIRST_NVRAM_PPV_SLOT));
                            if ((status == OK) && (card_data.card_slot_ref == (UBYTE)ppv_slot) && (card_data.expiration_date > current_time))
                            {
                                nvram_index = (UBYTE)loop_index;
                                break;
                            }
                            else
                            {
                                continue;
                            }
                        }
                    }
                    if (xstatus == XSTATUS_OK)
                    {
                        xstatus = PCATALOG_FindByRef(f_psc_general_catalog_handle, &p_prog_handle, &p_event_ref, &start_time);
                        if (xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF)
                        {
                            xstatus = CopyEvent(&p_prog_handle, x_prog_handle, p_event_ref, start_time,COPY_FROM_XTV_TO_PSCLITE,nvram_index);
                        }
                    }
                    if (xstatus == XSTATUS_OK)
                    {
                        xstatus = PCATALOG_GetPropNumber(f_psc_general_catalog_handle,p_prog_handle,E_XCATALOG_PROP_REMINDER_SHOWN,&reminder_prop_value);
                        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog :","PCATALOG_GetPropNumber xstatus[%d] reminder_prop_value[%u]",xstatus,reminder_prop_value));
                        if ((xstatus == XSTATUS_OK) && (reminder_prop_value == TRUE))
                        {
                            is_any_reminder_accepted = TRUE;
                        }
                        xstatus = XCATALOG_GetPropNumber(f_xtv_general_catalog_handle,x_prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &xprog_id);
                        AddEventToXTVProgIDList(p_prog_handle,xprog_id);
                    }
                }/* end if status == OK && is_event_expired == FALSE ... */
            }/* end if xstatus == XSTATUS_OK && is_remind == XTRUE ... */
        }/* end for (cat_index=0;cat_index... */
        /* If any event in catalog is in 'accepted' state then the remind list to notify should be re-created
           since it is Engine who notifes for Auto tune reminder */
        if(is_any_reminder_accepted == TRUE)
        {
            LPSXCTLGSER_ClearReminderListToNotify();
            xstatus = LPS_API_XCtlgCreateReminderListToNotify();
        }
    }/* end if xstatus == XSTATUS_OK */

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVRWRAP_CATALOG_SynchroniseRemindersOfPCatalogWithXCatalog : ","Return Status = %u", xstatus));

    return xstatus;
}
#endif
#endif /* !ENABLE_EMD_SUPPORT */

/**************************STATIC FUNCTION DEFINATIONS*****************************/


/********************* XTV Prog ID List Operations ***********************/

static void GetPSCProgHandlefromXTVProgID(XULONG xtv_prog_id, XUSHORT* psc_prog_handle)
{
    XUSHORT list_index = 0;

    for(list_index=0;list_index<EPGE_NV_NUM_ALLOWED_BOOKINGS;list_index++)
    {
        if(f_xtv_prog_id_list[list_index] == xtv_prog_id)
        {
            *psc_prog_handle = list_index+1;
            break;
        }
    }
}

static void AddEventToXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id)
{
    if(psc_prog_handle > 0 && psc_prog_handle <= EPGE_NV_NUM_ALLOWED_BOOKINGS)
    {
        f_xtv_prog_id_list[psc_prog_handle-1] = xtv_prog_id;
    }
}

static void DeleteEventFromXTVProgIDList(XUSHORT psc_prog_handle, XULONG xtv_prog_id)
{
    if(psc_prog_handle > 0 && psc_prog_handle <= EPGE_NV_NUM_ALLOWED_BOOKINGS)
    {
        f_xtv_prog_id_list[psc_prog_handle-1] = INVALID_PROGRAM_ID;
    }
}

static void InitialiseXTVProgIDList(void)
{
    XUSHORT list_index = 0;

    for(list_index=0;list_index<EPGE_NV_NUM_ALLOWED_BOOKINGS;list_index++)
    {
        f_xtv_prog_id_list[list_index] = INVALID_PROGRAM_ID;
    }
}


/************** Book event with XTV **************/
static XSTATUS CopyEvent(XPROGHANDLE* destinantion_prog_handle, XPROGHANDLE source_prog_handle,XLOCATOR_EVENT event_ref, XTIME start_time, COPY_DIRECTION direction, UBYTE ppv_nvram_slot_num)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG duration = 0;

    if(direction == COPY_FROM_PSCLITE_TO_XTV)
    {
        xstatus = PCATALOG_GetPropNumber(f_psc_general_catalog_handle, source_prog_handle, E_XCATALOG_PROP_DURATION, &duration);
        xstatus |= XCATALOG_AddItem(f_xtv_general_catalog_handle,destinantion_prog_handle,&event_ref,&start_time,(XDURATION)duration,F_XBOOKING_STRATEGY_REMIND);
    }else
    {
        xstatus = XCATALOG_GetPropNumber(f_xtv_general_catalog_handle, source_prog_handle, E_XCATALOG_PROP_DURATION, &duration);
        xstatus |= PCATALOG_AddItem(f_psc_general_catalog_handle,destinantion_prog_handle,&event_ref,&start_time,(XDURATION)duration,F_XBOOKING_STRATEGY_REMIND, ppv_nvram_slot_num);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_START_TIME, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_DURATION, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_EVENT_STATUS, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_RATING, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_GENRE, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_FLAGS, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_PRIORITY, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_PURCHASE_TAG, direction);
        xstatus |= CopyPropertyNumber(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_REMINDER_SHOWN, direction);

        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_CANCELLED, direction);
        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_DISAPPEARED, direction);
        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, direction);
        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, direction);
        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, direction);
        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_AUTO_TUNE, direction);
        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_TEMP, direction);
        xstatus |= CopyPropertyBool(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_CA_VIEWED, direction);

        xstatus |= CopyPropertyString(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_CHANNEL_NAME, direction);
        xstatus |= CopyPropertyString(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_EVENT_NAME, direction);
        xstatus |= CopyPropertyString(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_EXT_EVENT_DESCR, direction);

        xstatus |= CopyPropertyData(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, direction);
#ifdef FEATURE_EXT_EVENT_INFO
        xstatus |= CopyPropertyData(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO, direction);
#endif
        xstatus |= CopyPropertyData(*destinantion_prog_handle, source_prog_handle, E_XCATALOG_PROP_CA_SERV_DATA, direction);

        if(direction == COPY_FROM_PSCLITE_TO_XTV)
        {
            xstatus = XCATALOG_FinishProcess(f_xtv_general_catalog_handle, *destinantion_prog_handle, XTRUE);
        }
        else
        {
            xstatus = PCATALOG_FinishProcess(f_psc_general_catalog_handle, *destinantion_prog_handle, XTRUE);
        }
    }

    return xstatus;
}

static XSTATUS CopyPropertyNumber(XPROGHANDLE destinantion_prog_handle, XPROGHANDLE source_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XULONG pnum_value = 0;

    if(direction == COPY_FROM_PSCLITE_TO_XTV)
    {
        xstatus = PCATALOG_GetPropNumber(f_psc_general_catalog_handle, source_prog_handle, prop_num, &pnum_value);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = XCATALOG_SetPropNumber(f_xtv_general_catalog_handle, destinantion_prog_handle, prop_num, pnum_value);
        }
    }
    else
    {
        xstatus = XCATALOG_GetPropNumber(f_xtv_general_catalog_handle, source_prog_handle, prop_num, &pnum_value);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = PCATALOG_SetPropNumber(f_psc_general_catalog_handle, destinantion_prog_handle, prop_num, pnum_value);
        }
    }


    return xstatus;
}

static XSTATUS CopyPropertyBool(XPROGHANDLE destinantion_prog_handle, XPROGHANDLE source_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL pbool_value = XFALSE;

    if(direction == COPY_FROM_PSCLITE_TO_XTV)
    {
        xstatus = PCATALOG_GetPropBool(f_psc_general_catalog_handle, source_prog_handle, prop_num, &pbool_value);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = XCATALOG_SetPropBool(f_xtv_general_catalog_handle, destinantion_prog_handle, prop_num, pbool_value);
        }
    }
    else
    {
        xstatus = XCATALOG_GetPropBool(f_xtv_general_catalog_handle, source_prog_handle, prop_num, &pbool_value);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = PCATALOG_SetPropBool(f_psc_general_catalog_handle, destinantion_prog_handle, prop_num, pbool_value);
        }
    }

    return xstatus;
}

static XSTATUS CopyPropertyString(XPROGHANDLE destinantion_prog_handle, XPROGHANDLE source_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUCHAR pstring[MAX_STRING_LENGTH] = {0};

    if(direction == COPY_FROM_PSCLITE_TO_XTV)
    {
        xstatus = PCATALOG_GetPropString(f_psc_general_catalog_handle, source_prog_handle, prop_num, pstring);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = XCATALOG_SetPropString(f_xtv_general_catalog_handle, destinantion_prog_handle, prop_num, pstring);
        }
    }
    else
    {
        xstatus = XCATALOG_GetPropString(f_xtv_general_catalog_handle, source_prog_handle, prop_num, pstring);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = PCATALOG_SetPropString(f_psc_general_catalog_handle, destinantion_prog_handle, prop_num, pstring);
        }
    }


    return xstatus;
}

static XSTATUS CopyPropertyData(XPROGHANDLE destinantion_prog_handle, XPROGHANDLE source_prog_handle, XCATALOG_PROP prop_num, COPY_DIRECTION direction)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUCHAR pstring[MAX_STRING_LENGTH] = {0};
    XDATA pdata = {0};

#ifdef FEATURE_EXT_EVENT_INFO
    UBYTE *ext_evt_desc = NULL;
#endif

    pdata.data = pstring;

    switch (prop_num)
    {
        case E_XCATALOG_PROP_LOCATOR_EVENT:
            pdata.length = sizeof(XLOCATOR_EVENT);
            break;
#ifdef FEATURE_EXT_EVENT_INFO
        case E_XCATALOG_PROP_EXTENDED_EVENT_INFO:
            ext_evt_desc = (UBYTE *)APIMalloc(LPS_MAX_DVB_EXEVENT_INFO_LEN);

            if (NULL != ext_evt_desc)
            {
                pdata.data = ext_evt_desc;
                pdata.length = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
            }
            break;
#endif
        case E_XCATALOG_PROP_CA_SERV_DATA:
            pdata.length = XCA_SERV_DATA_MAX_LEN;
            break;
        default:
            pdata.length = MAX_STRING_LENGTH;
            break;
    }

    if(direction == COPY_FROM_PSCLITE_TO_XTV)
    {
        xstatus = PCATALOG_GetPropData(f_psc_general_catalog_handle, source_prog_handle, prop_num, &pdata);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = XCATALOG_SetPropData(f_xtv_general_catalog_handle, destinantion_prog_handle, prop_num, (XCDATA *)&pdata);
        }
    }
    else
    {
        xstatus = XCATALOG_GetPropData(f_xtv_general_catalog_handle, source_prog_handle, prop_num, &pdata);
        if(xstatus ==XSTATUS_OK)
        {
            xstatus = PCATALOG_SetPropData(f_psc_general_catalog_handle, destinantion_prog_handle, prop_num, &pdata);
        }
    }

#ifdef FEATURE_EXT_EVENT_INFO
    if (NULL != ext_evt_desc)
    {
        APIFree((void *)ext_evt_desc);
    }
#endif

    return xstatus;
}

static void HandleBookingUpgrade(_in_ XCATHANDLE x_cat_handle, _in_ XPROGHANDLE x_prog_handle, _in_ XULONG xtv_prog_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    NVRAM_BOOKED_PROGRAM booked_program = {0};
    USHORT nvram_slot = NVRAM_ILLEGAL_SLOT_NUMBER;

    xstatus = PSCLITE_GetNVRAMSlot(x_cat_handle, x_prog_handle, &nvram_slot);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " HandleBookingUpgrade: ",
        "PSCLITE_GetNVRAMSlot xstatus = %u, nvram_slot = %u", xstatus, nvram_slot));

    if(xstatus == XSTATUS_OK)
    {
        if(nvram_slot < FIRST_NVRAM_PPV_SLOT)
        {
            PCATALOG_CommitDeleteItem(x_cat_handle, x_prog_handle);
        }
        else
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " HandleBookingUpgrade: ",
                "PPV Event"));
            /* In case of PPV booking upgrade, booking_flags for that slot will
            be changed to XTV_BOOK_FOR_HISTORY and delete event from the catalog
            only(not from NVRAM) */
            if(STORAGE_API_GetBookedProgram(&booked_program,nvram_slot) == OK)
            {
                booked_program.booking_flags = XTV_BOOK_FOR_HISTORY;
                STORAGE_API_PutBookedProgram(&booked_program,nvram_slot);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " HandleBookingUpgrade: ",
                    "XTV_BOOK_FOR_HISTORY"));
            }
            PSCLITE_RemoveItemFromCatalog(nvram_slot);
        }
        DeleteEventFromXTVProgIDList(x_prog_handle, xtv_prog_id);
    }
}

/*
1. During synch process, events other than BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND &
BOOKING_TYPE_SCHEDULE_REMIND will not be added to XTVProgIDList
2. So PPV event with booking type as XTV_BOOK_FOR_HISTORY will not be added in XTVProgIDList
3. So get the NVRAM slot by comparing PPV event ref & event ref of each PPV nvram slot
*/
static USHORT GetHiddenBookingNVRAMSlotFromEventRef(_in_ XLOCATOR_EVENT *event_ref)
{
    STATUS status = ERROR;
    USHORT loop_index = 0;
    XBOOL is_valid  = XTRUE ;
    NVRAM_BOOKED_PROGRAM booked = {0};
    DVB_EVENT_REF dvb_event_ref = {0};
    USHORT nvram_slot = NVRAM_ILLEGAL_SLOT_NUMBER;

    status = APIXLocatorEventRead(event_ref, &is_valid, &dvb_event_ref);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " GetHiddenBookingNVRAMSlotFromEventRef: ",
        "APIXLocatorEventRead status = %u",status));

    if(status == OK)
    {
        for(loop_index = FIRST_NVRAM_PPV_SLOT; loop_index < EPGE_NV_NUM_ALLOWED_BOOKINGS; loop_index++)
        {
            status = STORAGE_API_GetBookedProgram(&booked, loop_index);

            if((status == OK) &&
                (TRUE == LPS_UTIL_CompareDVBEventRef(&dvb_event_ref, &(booked.event_ref))))
            {
                nvram_slot = loop_index;
                break;
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " GetHiddenBookingNVRAMSlotFromEventRef: ",
        "nvram_slot = %u",nvram_slot));

    return nvram_slot;
}

