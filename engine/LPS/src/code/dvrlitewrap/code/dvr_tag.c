/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  dvr_tag.c                                           *
*  Author              :  Asha Thampi                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   pranayj  $$Date:   Sept 11 2012 17:33:00  $
*
*******************************************************************************/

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
#include "apiprov.h"
#include "apiofs.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dvrwrapper.h"
#include "dvr_tag.h"

#include "lps_debug.h"

/*****************************************************************************/
/* XTAG functions section */
/* @addtogroup x37_xtag_operations  */

/* These functions are active only if XTV is enabled and XTAG is available */

/*****************************************************************************
    @brief Opens a new XTAG view.
    @param[out] xtag_view_handle : The handle for the new tag view.
    @param[in] app_name : The name for the new xtag (used for debug purposes only).
                         {SIZENULL SIZECONST(256)}
    @param[in] filter_type :  Filter type for the view XTAG_FILTER_FUNC_TYPE
    @param[in] sort_type : Sort type of the view XTAG_SORT_FUNC_TYPE
    @return #XSTATUS_OK  - Upon successful completion.
    @return #XTAG_ERR_NOT_READY_YET  - error value if xtag is not initialised.
    @return #XTAG_ERR_MAX_VIEWS error - value if maximum nuber of views is reached.
    @see XTAG_Close()

*****************************************************************************/
XSTATUS DVR_TAG_Open( _out_ XTAG_VIEW_HANDLE *tag_view_handle, _in_ XSTRING app_name,
                                           _in_ XTAG_FILTER_FUNC_TYPE filter_type,
                                           _in_ XTAG_SORT_FUNC_TYPE sort_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_Open ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_Open(tag_view_handle,app_name, filter_type,sort_type);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_Open ",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_Open : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
@brief Sets a SHORT property for the specified program handle.
@param[in] tag_view_handle : The handle for the xtag.   {HANDLE}
@param[in] tag_handle : The handle for the item to be updated.
@param[in] prop : The property to set.
@param[in] propval : The new data for that property.
@return #XSTATUS_OK - Upon successful completion.
@return Other #XSTATUS - value if an error occurred.
*****************************************************************************/
XSTATUS DVR_TAG_SetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XUSHORT propval)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_SetPropNumberShort ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_SetPropNumberShort(tag_view_handle,tag_handle,prop,propval);
    }
    else if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_SetPropNumberShort :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_SetPropNumberShort : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
@brief Retrieves a short property for the specified program.
@param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
@param[in] tag_handle : The handle for the tag.
@param[in] prop : The property to get.
@param[out] propval : The value of the given property.
@return #XSTATUS_OK - Upon successful completion.
@return Other #XSTATUS - value if an error occurred.
*****************************************************************************/
XSTATUS DVR_TAG_GetPropNumberShort(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _out_ XUSHORT *propval )
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_GetPropNumberShort ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_GetPropNumberShort(tag_view_handle,tag_handle,prop,propval);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_GetPropNumberShort :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_GetPropNumberShort : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
@brief Sets a LONG property for the specified program handle.
@param[in] tag_view_handle : The handle for the xtag.   {HANDLE}
@param[in] tag_handle : The handle for the item to be updated.
@param[in] prop : The property to set.
@param[in] propval : The new data for that property.
@return #XSTATUS_OK - Upon successful completion.
@return Other #XSTATUS - value if an error occurred.
*****************************************************************************/
XSTATUS DVR_TAG_SetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XULONG propval)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_SetPropNumberLong ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_SetPropNumberLong(tag_view_handle,tag_handle,prop,propval);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_SetPropNumberLong :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_SetPropNumberLong : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
@brief Retrieves a LONG property for the specified program.
@param[in] tag_view_handle : The handle for the xtag. {HANDLE}
@param[in] tag_handle : The handle for the tag.
@param[in] prop : The property to get.
@param[out] propval : The value of the given property.
@return #XSTATUS_OK - Upon successful completion.
@return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_GetPropNumberLong(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _out_ XULONG *propval)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_GetPropNumberLong ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_GetPropNumberLong(tag_view_handle,tag_handle,prop,propval);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_GetPropNumberLong :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_GetPropNumberLong : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief Sets a Boolean property for the tag handle specified.
    @param[in] tag_view_handle : The handle for the xtag.  {HANDLE}
    @param[in] tag_handle : The handle for the item to be updated.
    @param[in] prop : The property to set.
    @param[in] propval : The new data for that property.
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_SetPropBool(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XBOOL propval)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_SetPropBool ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_SetPropBool(tag_view_handle,tag_handle,prop,propval);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_SetPropBool :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_SetPropBool : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
    @brief Retrieves a Boolean property for the specified xtag.
    @param[in] tag_view_handle : The handle for the xtag  {HANDLE}
    @param[in] tag_handle : The handle for the tag
    @param[in] prop : The property to get.
    @param[out] propval : The value of the given property.
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_GetPropBool(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop,  _out_ XBOOL *propval)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_GetPropBool ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_GetPropBool(tag_view_handle,tag_handle,prop,propval);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_GetPropBool :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_GetPropBool : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
    @brief Sets a null-terminated string property for the specified tag handle.
    @param[in] tag_view_handle : The handle for the xtag.  {HANDLE}
    @param[in] tag_handle : The handle for the item to be updated.
    @param[in] prop : The property to set.
    @param[in] str : The new data for that property
                     (the maximum length  depends on the property).
                     {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_SetPropString (_in_ XTAG_VIEW_HANDLE     tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _in_ XSTRING str)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_SetPropString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_SetPropString(tag_view_handle,tag_handle,prop,str);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_SetPropString :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_SetPropString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
    @brief Retrieves a null-terminated string property for the specified tag.
    @param[in] tag_view_handle : The handle for the xtag  {HANDLE}
    @param[in] tag_handle : The handle for the tag
    @param[in] prop : The property to get.
    @param[in] str : The string contained in the property
                     (max length depends on the property)
                     {SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN)}
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_GetPropString (_in_ XTAG_VIEW_HANDLE     tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ E_XTAG_PROP prop, _out_ XSTRING str)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_GetPropString ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_GetPropString(tag_view_handle,tag_handle,prop,str);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_GetPropString :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_GetPropString : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
@brief Sets a data property for the specified tag handle.
    @param[in] tag_view_handle : The handle for the xtag.   {HANDLE}
    @param[in] tag_handle : The handle for the item to be updated.
    @param[in] prop : The property to set.
    @param[in,out] pVal : The new data for that property.
                         The length field of the XDATA* parameter that is passed
                         in is the length of pData -> data, it should not exceed
                         maximum length of the property.
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_SetPropData (_in_  XTAG_VIEW_HANDLE    tag_view_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _in_ XDATA *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_SetPropData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_SetPropData(tag_view_handle,tag_handle,prop,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_SetPropData :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_SetPropData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief Retrieves a data property for the specified tag.
    @param[in] tag_view_handle : The handle for the xtag   {HANDLE}
    @param[in] tag_handle : The handle for the tag
    @param[in] prop : The property to get.
    @param[in,out] pVal : The current data for that property.
                          The length field of the XDATA* parameter that is passed
                          in by the caller is the available space for data as
                          allocated by the caller and should not exceed the maximum
                          length of the property. The value returned is the maximum
                          length of the property and not the length of the actual
                          content. XTAG is responsible for not using more than the
                          available space as specified by that field.
   @return #XSTATUS_OK - Upon successful completion.
   @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_GetPropData (_in_  XTAG_VIEW_HANDLE    tag_view_handle,_in_ XTAG_TAG_HANDLE tag_handle, _in_  E_XTAG_PROP prop, _out_ XDATA *pVal)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_GetPropData ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_GetPropData(tag_view_handle,tag_handle,prop,pVal);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_GetPropData :",
            "not supported in Live mode\n"));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_GetPropData : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief Retrieves the number of entries in the given XTAG view.
    @param[in] tag_view_handle : The handle for the xtag  {HANDLE}
    @param[out] pNum : The number of entries in the given xtag.
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_GetNumItems (_in_  XTAG_VIEW_HANDLE tag_view_handle,_out_ XUSHORT *pNum)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_GetNumItems ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_GetNumItems(tag_view_handle,pNum);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_GetNumItems :",
            "not supported in Live mode\n"));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_GetNumItems : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
    @brief Retrieves an item at a given index in the xtag handle.
    @param[in] tag_view_handle : The handle for the xtag. {HANDLE}
    @param[in] indx : The index of the item in this xtag handle.
    @param[out] tag_handle : The handle for the item at the given 'index'.
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/

XSTATUS DVR_TAG_GetItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XUSHORT indx,_out_ XTAG_TAG_HANDLE *tag_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_GetNumItems ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_GetItem(tag_view_handle,indx,tag_handle);
    }
    else
    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_GetNumItems :",
            "not supported in Live mode\n"));
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_GetNumItems : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief Closes a xtag view .
    @param[in] tag_view_handle : The handle for the xtag. {HANDLE}
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.
*****************************************************************************/
XSTATUS DVR_TAG_Close(_in_ XTAG_VIEW_HANDLE tag_view_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_Close ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_Close(tag_view_handle);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_Close :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_Close : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************

    @brief To create a new tag. returns tag handle
    @param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
    @param[out] tag_handle : Handle to Xtag new tag created
    @return #XSTATUS_OK - Upon successful completion.
    @return #XTAG_ERR_DB_FULL - error value if maximum tags are created. MAX value is 64
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_AddItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _out_ XTAG_TAG_HANDLE *tag_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_AddItem "));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_AddItem(tag_view_handle,tag_handle);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_AddItem :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_AddItem : ",
        "Return Status = %u", xstatus));

    return xstatus;
}

/*****************************************************************************
    @brief This API checks wether the particular event is associated
            with the folder specified
    @param[in] cat_handle : The handle for the catalog view. {HANDLE}
    @param[in] prog_handle : The program handle to check event is associated
    @param[in] tag_handle : Handle to tag, to check event is associated with it
    @param[out] has_locked_event : returns XTRUE if event is associated with the tag
                                   or XFALSE if th event is not associated.
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.
*****************************************************************************/

XSTATUS DVR_TAG_IsEventAssociated(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *is_associated)

{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_IsEventAssociated ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_IsEventAssociated(cat_handle,prog_handle,tag_handle,is_associated);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_IsEventAssociated :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_IsEventAssociated : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


/*****************************************************************************
    @brief This associates particular event with the tag specified
    @param[in] tag_handle : The taghandle to which event to be associated
    @param[in] cat_handle : The handle for the catalog view. {HANDLE}
    @param[in] prog_handle : The handle to the event which needs to be associated
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_TagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_TagEvent ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_TagEvent(tag_handle,cat_handle,prog_handle);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_TagEvent :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_TagEvent : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief This associates group of events to a particular tag
    @param[in] tag_handle : The taghandle to which event to be associated
    @param[in] cat_handle : The handle for the catalog view. {HANDLE}
    @param[in] prog_handle : Pointer to array of program handle which needs to be associated
    @param[in] NoOfEntries : Number of programs (events) to be associated
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_TagSelectedEvents(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE *prog_handle,_in_  XULONG NoOfEntries)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_TagEvent ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_TagSelectedEvents(tag_handle,cat_handle,prog_handle,NoOfEntries);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_TagEvent :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_TagEvent : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief This locks the TAG view.
    @param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_Lock(_in_ XTAG_VIEW_HANDLE tag_view_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_Lock ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_Lock(tag_view_handle);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_Lock :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_Lock : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief This unloks the TAG view.
    @param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.
*****************************************************************************/
XSTATUS DVR_TAG_Unlock(_in_ XTAG_VIEW_HANDLE tag_view_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_UnLock ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_UnLock(tag_view_handle);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_UnLock :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_UnLock : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
      @brief This API returns wether Tag has locked events inside it
      @param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
      @param[in] tag_handle : Handle to tag in which number of events to be checked
      @param[out] has_locked_event : returns XTRUE if locked events are present
                                     or XFALSE if there are no locked events
      @return #XSTATUS_OK - Upon successful completion.
      @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_HasLockEvents(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _out_ XBOOL *has_locked_event)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_HasLockEvents ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        //xstatus = XTAG_HasLockEvents(tag_view_handle,tag_handle,has_locked_event);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_HasLockEvents :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_HasLockEvents : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
      @brief This API delets the TAG and events inside it with the criteria specified
      @param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
      @param[in] tag_handle : Handle to tag which needs to be deleted
      @param[in] delete_strategy : enum with strategy specified XTAG_DELETION_STRATEGY.
                                   E_XTAG_DELETION_STRATEGY_ALL deletes all the events and tag
                                   E_XTAG_DELETION_STRATEGY_UNLOCKED deletes only
                                   unlocked events inside the tag not the tag
      @return #XSTATUS_OK - Upon successful completion.
      @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_DeleteItem(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle, _in_ XTAG_DELETION_STRATEGY delete_strategy)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_DeleteItem ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        //xstatus = XTAG_DeleteItem(tag_view_handle,tag_handle,delete_strategy);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_DeleteItem not :",
            "supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_DeleteItem : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief This disassociates particular event with the tag specified
    @param[in] tag_handle : The taghandle to which event to be disassociated
    @param[in] cat_handle : The handle for the catalog view. {HANDLE}
    @param[in] prog_handle : The handle to the event which needs to be associated
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_UntagEvent(_in_ XTAG_TAG_HANDLE tag_handle, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_UntagEvent ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_UntagEvent(tag_handle,cat_handle,prog_handle);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_UntagEvent :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_UntagEvent : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief This disassociates all events belonging to tag specified
    @param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
    @param[in] tag_handle :  The taghandle to which event to be associated -
                             Handle to tag, where all events associated with it is removed
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.

*****************************************************************************/
XSTATUS DVR_TAG_UnTagAllEvents(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_TAG_HANDLE tag_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_UnTagAllEvents ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_UnTagAllEvents(tag_view_handle,tag_handle);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_UnTagAllEvents :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_UnTagAllEvents : ",
        "Return Status = %u", xstatus));

    return xstatus;
}
/*****************************************************************************
    @brief This sets filter and sort type for particular tag view specied
    @param[in] tag_view_handle : The handle for the xtag view. {HANDLE}
    @param[in] filter_type : filter type XTAG_FILTER_FUNC_TYPE
    @param[in] sort_type : sort type XTAG_SORT_FUNC_TYPE
    @return #XSTATUS_OK - Upon successful completion.
    @return Other #XSTATUS - value if an error occurred.
*****************************************************************************/
XSTATUS DVR_TAG_FilterSortType(_in_ XTAG_VIEW_HANDLE tag_view_handle, _in_ XTAG_FILTER_FUNC_TYPE filter_type, _in_ XTAG_SORT_FUNC_TYPE sort_type)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " DVR_TAG_FilterSortType ", "Entry"));

    if(DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_PVR)
    {
        xstatus = XTAG_FilterSortType(tag_view_handle,filter_type,sort_type);
    }
    else if (DVRWRAP_GetCurrentMode() == DVRWRAP_MODE_LIVE)
    {
        LPS_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE, " DVR_TAG_FilterSortType :",
            "not supported in Live mode\n"));
    }

    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " DVR_TAG_FilterSortType : ",
        "Return Status = %u", xstatus));

    return xstatus;
}


