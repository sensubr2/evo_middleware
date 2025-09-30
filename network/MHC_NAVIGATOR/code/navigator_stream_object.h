/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : NAVIGATOR
 *  Task/Module Name    :
 *  File Name           : navibrowsemgr.h
 *  Author              : Raghavendra Vemappa
 *  Originated          :
 *
 *  Description         : Navigator Browse sessions management file.
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef NAV_STREAMOBJECT_H_INCLUDED
#define NAV_STREAMOBJECT_H_INCLUDED


/**************************************************
  Initialization methods
 *************************************************/
#define NAV_MAX_STREAM_OBJECTS                  10

#define NAV_STROBJ_BROWSE_PARAM_COUNT                      ( 6 )


typedef enum nav_operation_type
{
    NAV_OPR_TYPE_INVALID ,
    NAV_OPR_TYPE_BROWSE,
    NAV_OPR_TYPE_SEARCH,
    NAV_OPR_TYPE_MAX
}NAV_OPERATION_TYPE;


typedef struct nav_strobj_pending_browse_param_info
{
    NAV_UBYTE pending_param_bit;
    void* filler_fp;
}NAV_STROBJ_PENDING_BROWSE_PARAM_INFO;

typedef struct nav_stream_object
{
    NAV_BOOL            in_use;
    NAV_OPERATION_TYPE  opr_type;
    NAV_ULONG           handle;
    void*               client_cb_func;
    NAV_ULONG           bitmask_of_pending_params;
    SYSTEMUTIL_XML_Document_t xml_doc;
}NAV_STREAM_OBJECT;



typedef enum  _nav_int_status
{
    NAV_INT_STATUS_OK,
    NAV_INT_STATUS_NOT_OK,
    NAV_INT_STATUS_INVALID_PARAMS,
    NAV_INT_STATUS_INITIALIZE_LATER
}NAV_INT_STATUS;


typedef struct _nav_strobj_invoke_payload
{
        NAV_ULONG       hStreamObject;
        NAV_ULONG       device_id;
        NAV_UBYTE       device_udn[NAV_MAX_UDN_LEN];
    NAV_USER_COOKIE                  user_ctx;
}NAV_STROBJ_INVOKE_PAYLOAD;


/******************************************************************************
 *
 *  Function Name : NAV_StreamObj_StreamObjectHandler
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the Navigator handler function used to initiate the browse
 *              request with the device(particular server).
 *              Ref: Application can initiate 3 simultaneous browse operation requests
 *                   with single browse session handle.
 *
 *  \param[in]: NAV_OPERATION_HANDLE - Browser session handle
 *
 *  \return   : NAV_API_STATUS
 *                 NAV_STATUS_OK - Successfully destroyed/reset browser session
 *                 NAV_STATUS_NOT_OK - Failed to delete browser session
 ******************************************************************************/
NAV_API_STATUS NAV_StreamObj_StreamObjectHandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle);

#if NAV_DEBUG_LEVEL > 0

NAV_UBYTE* NAV_StreamObj_GetXMLAtHandle(NAV_IN  NAV_ULONG  handle);

#endif
#endif
