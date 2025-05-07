/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :  CableVision
*  Task/Module Name         :  PLAYER
*  File Name                :  player_ofsinterface.c
*  Author                   :  Pranay A
*  Originated               :  April 5 2013
*
*  Description              :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:    $$ Date:     $
*
******************************************************************************/


/*standard includes*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION

#include <stdarg.h>
#include "type.h"
#include "ucos.h"

/*api includes*/
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "ofs.h"
#include "api_cmm.h"
#include "coretask.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "apiplay.h"
#include "mem_obj.h"
/*intramodule includes*/
#include "play.h"


#include "v_cable.h"
#include "player_ofsinterface.h"
#include "plevent.h"
#include "ip_types.h"
#include "player_serverselection.h"



static STATUS SetOfsHttpResponseHeaderRequired(OBJ_TAG object_tag);

static STATUS SetOfsObjectTimeout(OBJ_TAG object_tag);

static STATUS SetOfsObjectExtraInfo(OBJ_TAG object_tag);

void Process_EV_PLAYER_OBJECT_NOT_ACQUIRED(void *payload,UBYTE payload_size);

void Process_EV_PLAYER_OBJECT_ACQUIRED(void *payload,UBYTE payload_size);

void Process_EV_PLAYER_OBJECT_HEADER_ACQUIRED(void *payload,UBYTE payload_size);
STATUS Process_Header_Acquired(void *payload);
STATUS Process_Object_NOT_Acquired(void *payload);
STATUS Process_Object_Acquired(void *payload);

STATUS Post_To_Player_Task(void * pload,ULONG pload_size,ULONG event);


static STATUS RegisterOfsClient(OBJ_TAG *obj_tag);

ULONG GetNodeGroup(VOD_CABLE_PLAYER_SESSION* player_session_handle);
static STATUS GetContentLength(VOD_CABLE_PLAYER_SESSION  *player_session_handle , ULONG *value);

static STATUS SetOfsPropertyforPlayer(OBJ_TAG object_tag);
ULONG GetPlayerSessionDetailsFromObjTag(OBJ_TAG obj_tag);
void Ofs_Server_selection_CB(ULONG event, void *payload, UBYTE payload_size);

static SETOFSPROPERTY f_set_object_property[]=
{
    SetOfsObjectTimeout,
    SetOfsObjectExtraInfo,
    SetOfsHttpResponseHeaderRequired,
    NULL
};



static PLAYER_CALLBACK_HANDLER f_PLAYER_CALLBACK_HANDLER[] =
{
   {EV_OFS_OBJ_HEADER_ACQUIRED           ,Process_EV_PLAYER_OBJECT_HEADER_ACQUIRED},
   {EV_OFS_OBJECT_ACQUIRED               ,Process_EV_PLAYER_OBJECT_ACQUIRED},
   {EV_OFS_OBJECT_NOT_ACQUIRED           ,Process_EV_PLAYER_OBJECT_NOT_ACQUIRED},
   {EV_NONE                              ,NULL},

};


STATUS VodCablePlayerSendHttpRequest(VOD_CABLE_PLAYER_SESSION *session,UBYTE *srm_url)
{

    UBYTE read_mode[2] = "r";
    STATUS status = NOT_OK;

    session->object_tag = HTTP_REQ_INVALID_OBJECT_TAG;
    session->mem_block.tag = NULL;

    status = RegisterOfsClient(&session->object_tag);

    if( OK == status )
    {
        status = SetOfsPropertyforPlayer(session->object_tag);

        if( OK == status )
        {
            status = OFSOpenObjectEx((const UBYTE*)srm_url,read_mode,0,session->object_tag,Ofs_Server_selection_CB);
        }
    }

    if( OK != status )
    {
        if( session->object_tag != HTTP_REQ_INVALID_OBJECT_TAG )
        {
            OFSClose(session->object_tag);
            session->object_tag = HTTP_REQ_INVALID_OBJECT_TAG;
        }
    }

    HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
    INS_FILE_LINE,
    "VodCablePlayerSendHttpRequest",
    "Status = %d", status));

    return status;
}


/***********************************************************************************
*******************************  PLAYER event handler **************************************
************************************* ***********************************************/
void Process_EV_PLAYER_OBJECT_NOT_ACQUIRED(void *payload,UBYTE payload_size)
{
    STATUS status = NOT_OK;
    PL_PLAYER_OBJECT_NOT_ACQUIRED pload = {0};

    pload.player_event_handler = Process_Object_NOT_Acquired;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    status = Post_To_Player_Task(&pload,sizeof(pload),PLAYER_EV_OBJECT_NOT_ACQUIRED);
    if (status != OK)
    {
        OFSClose(pload.http_ofs_payload.object_tag);

    }

}

void Process_EV_PLAYER_OBJECT_ACQUIRED(void *payload,UBYTE payload_size)
{
    STATUS status = NOT_OK;
    PL_PLAYER_OBJECT_ACQUIRED pload = {0};

    pload.player_event_handler = Process_Object_Acquired;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    status = Post_To_Player_Task(&pload,sizeof(pload),PLAYER_EV_OBJECT_ACQUIRED);
    if (status != OK)
    {
        OFSClose(pload.http_ofs_payload.object_tag);

    }

}

void Process_EV_PLAYER_OBJECT_HEADER_ACQUIRED(void *payload,UBYTE payload_size)
{
    STATUS status = NOT_OK;
    PL_PLAYER_OBJ_HEADER_ACQUIRED pload = {0};

    pload.player_event_handler = Process_Header_Acquired;
    memcpy(&pload.http_ofs_payload,payload,payload_size);
    status = Post_To_Player_Task(&pload,sizeof(pload),PLAYER_EV_OBJECT_HEADER_ACQUIRED);
    if (status != OK)
    {
        OFSClose(pload.http_ofs_payload.object_tag);

    }

}
STATUS Post_To_Player_Task(void * pload,ULONG pload_size,ULONG event)
{
    STATUS status = OK;
    if(OSQEasyPost(pload,
                   pload_size,
                   PLAYER_EV_QUEUE,
                   OSGetTaskID(),
                   PLAYER_TASK,
                   event) != OS_NO_ERR)
    {
        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Post_To_Player_Task",
                "ERROR - OSQEasyPost failed !!! "));

        status = NOT_OK;
    }
    return status;
}


void Ofs_Server_selection_CB(ULONG event, void *payload, UBYTE payload_size)
{
    PLAYER_CALLBACK_HANDLER *callback_handler = f_PLAYER_CALLBACK_HANDLER;


    while(callback_handler->Handler)
    {
        if (event == callback_handler->event)  /* found handler */
        {
            (*callback_handler->Handler)(payload,payload_size);
            break; /* from while loop */
        }
        callback_handler++; /* try next handler */
    }
}

/*******************************************************************************
 *
 *  Function Name : GetPlayerSessionDetailsFromObjTag
 *  Description   : Returns player session handle from object tag
 *
 *
 *
 *  Parameters    : OBJ tag.
 *
 *  Returns       : player handle
 *
 ******************************************************************************/

ULONG GetPlayerSessionDetailsFromObjTag(OBJ_TAG obj_tag)
{
    ULONG i = 0;
    ULONG player_handle   = 0;


    for(i = 0; i < MAX_PLAYER_SESSIONS; i++)
    {

        if(g_vod_cable_player.vod_cable_session[i].object_tag == obj_tag)
        {
            player_handle = (ULONG)&g_vod_cable_player.vod_cable_session[i];
            break;
        }

    }

    if (0 == player_handle)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "GetPlayerSessionDetailsFromObjTag",
            "ERROR Handle not found, returned NULL "));
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "GetPlayerSessionDetailsFromObjTag",
            "Handle is [0x%x] for tag [0x%x]",
            player_handle,obj_tag));
    }

    return player_handle;
}
/*******************************************************************************
 *
 *  Function Name : GetContentLength
 *  Description   : Returns content length
 *
 *
 *
 *  Parameters    : VOD_CABLE_PLAYER_SESSION*
 *
 *  Returns       : STATUS  OK
 *                          NOT_OK
 ******************************************************************************/

static STATUS GetContentLength(VOD_CABLE_PLAYER_SESSION  *player_session_handle , ULONG *value)
{
    OFS_OBJ_PROPERTY  obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};    /*The content length is ULONG ULONG max value 2^64
                                                                                                                  *which can have max 20 char*/
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;     /* Length of content length */
    STATUS status = NOT_OK;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));


    obj_property.type = OFS_HTTP_HEADER_ENTRY;
    obj_property.property.one_header_entry.entry = content_len_hdr;
    obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
    obj_property.property.one_header_entry.value_length = &content_str_len;
    obj_property.property.one_header_entry.value = content_len_str;

    status = OFSGetObjectProperty(player_session_handle->object_tag, &obj_property);
    if (status == OK)
    {
        *value = atoi((const char *)content_len_str);

    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "GetContentLength",
                    "Error return APIOfsGetObjectProperty Header entry"));
    }
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "GetContentLength",
             "Content Length is [%d] ",*value));


    return status;

 }


/*******************************************************************************************************
 *
 *  Function Name : GetNodeGroup
 *  Description   : Return node group
 *
 *  Parameters    : VOD_CABLE_PLAYER_SESSION*
 *  Returns       :   node_group
 *
 ********************************************************************************************************/
ULONG GetNodeGroup(VOD_CABLE_PLAYER_SESSION* player_session_handle)
{
    return player_session_handle->group_id;
}

/*******************************************************************************************************
 *
 *  Function Name : Process_Header_Acquired
 *  Description   : Processes EV_PLAYER_OBJECT_HEADER_ACQUIRED event
 *
 *  Parameters    : payload
 *  Returns       : STATUS  OK
 *                          NOT_OK
 ********************************************************************************************************/
STATUS Process_Header_Acquired(void *payload)
{

    STATUS status = NOT_OK;
    ULONG value = 0;
    ULONG bytes_read = 0;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_TYPE player_type = VOD_CABLE_PLAYER;
    USHORT player_error_code = IP_PLAYER_CLIENT_CREATE_FAILURE;


    PL_PLAYER_OBJ_HEADER_ACQUIRED *pl_player_pl = (PL_PLAYER_OBJ_HEADER_ACQUIRED *)payload;
    PL_OFS_OBJ_HEADER_ACQUIRED* pl_obj_header_acquired = &pl_player_pl->http_ofs_payload;

    VOD_CABLE_PLAYER_SESSION* player_session_handle =(VOD_CABLE_PLAYER_SESSION*)GetPlayerSessionDetailsFromObjTag(pl_obj_header_acquired->object_tag);


    if(player_session_handle != NULL)
    {
        status = GetContentLength(player_session_handle,&value);


        if(( status == OK) && (value !=0))
        {

            ResetMemoryObject(&player_session_handle->mem_block);

            player_session_handle->mem_block.size = value+1;/*+1 done for '\0'*/

            status = RequestMemory(&player_session_handle->mem_block);
            if (status == OK)
            {

                memset(player_session_handle->mem_block.ptr,0,player_session_handle->mem_block.size);

                status = OFSReadObject(player_session_handle->object_tag,
                                    player_session_handle->mem_block.ptr,
                                    player_session_handle->mem_block.size,
                                    &bytes_read,
                                    FALSE);

            }
        }
        else
        {
            OFSClose(player_session_handle->object_tag);

            GetPlayerObjectFromType(player_type, &player_object);

            HandlePlayerSessionCreationFailure(player_object, &player_session_handle->session_object,
                                             player_error_code);
            ReleaseMemory(&player_session_handle->mem_block);

        }

    }
    else
    {
        OFSClose(pl_obj_header_acquired->object_tag);

    }

    return status;
}

/*******************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED
 *  Description   : Processes EV_PLAYER_OBJECT_ACQUIRED event
 *
 *  Parameters    : payload
 * Returns       : STATUS  OK
 *                          NOT_OK
 *
 ********************************************************************************************************/
STATUS Process_Object_Acquired(void *payload)
{

    STATUS status = NOT_OK;
    ULONG node = 0;
    PLAYER_SERVER_IP server_list ;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_TYPE player_type = VOD_CABLE_PLAYER;
    USHORT player_error_code = IP_PLAYER_CLIENT_CREATE_FAILURE;

    PL_PLAYER_OBJECT_ACQUIRED* pl_player_pl = (PL_PLAYER_OBJECT_ACQUIRED *)payload;
    PL_OFS_OBJECT_ACQUIRED* pl_obj_acquired = &pl_player_pl->http_ofs_payload;
    VOD_CABLE_PLAYER_SESSION* player_session_handle =(VOD_CABLE_PLAYER_SESSION*)GetPlayerSessionDetailsFromObjTag(pl_obj_acquired->object_tag);
    memset(&server_list,0,sizeof(PLAYER_SERVER_IP));

    if(player_session_handle != NULL)
    {
        node =  GetNodeGroup(player_session_handle);

        OFSClose(player_session_handle->object_tag);
        player_session_handle->object_tag = HTTP_REQ_INVALID_OBJECT_TAG;


        status = ExtractVODServerIP(&player_session_handle->mem_block,node,&server_list);

        if (status != OK)
        {

            ReleaseMemory(&player_session_handle->mem_block);

            GetPlayerObjectFromType(player_type, &player_object);

            HandlePlayerSessionCreationFailure(player_object,
            &player_session_handle->session_object,
                                      player_error_code);
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Process_Object_Acquired",
                              "SERVER_DETAILS ip = [%s] , port = [%d]",server_list.ip,server_list.port));

        }

    }
    else
    {
        OFSClose(pl_obj_acquired->object_tag);

    }
    return status;
}

/*******************************************************************************************************
 *
 *  Function Name : Process_Ev_OBJECT_NOT_ACQUIRED
 *  Description   : Processes EV_PLAYER_OBJECT_NOT_ACQUIRED event
 *
 *  Parameters    : payload
 *  Returns       : STATUS  OK
 *                          NOT_OK
 *
 ********************************************************************************************************/
STATUS Process_Object_NOT_Acquired(void *payload)
{

    STATUS status = NOT_OK;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_TYPE player_type = VOD_CABLE_PLAYER;
    USHORT player_error_code = IP_PLAYER_CLIENT_CREATE_FAILURE;
    PL_PLAYER_OBJECT_NOT_ACQUIRED *pl_player_pl = (PL_PLAYER_OBJECT_NOT_ACQUIRED *)payload;

    PL_OFS_OBJECT_NOT_ACQUIRED *pl_obj_not_acquired = &pl_player_pl->http_ofs_payload;
    VOD_CABLE_PLAYER_SESSION* player_session_handle =(VOD_CABLE_PLAYER_SESSION*)GetPlayerSessionDetailsFromObjTag(pl_obj_not_acquired->object_tag);

    if( player_session_handle !=NULL )
    {
        player_error_code = pl_obj_not_acquired->status;

        HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "Process_Object_NOT_Acquired",
                            "Object Not Acquired, status = %u",
                            pl_obj_not_acquired->status));

        OFSClose(player_session_handle->object_tag);

        ReleaseMemory(&player_session_handle->mem_block);

        GetPlayerObjectFromType(player_type, &player_object);

        HandlePlayerSessionCreationFailure(player_object, &player_session_handle->session_object,
                                                player_error_code);
    }
    else
    {
        OFSClose(pl_obj_not_acquired->object_tag);
    }
    return status;
}





/***********************************************************************************
*******************************  OFS property configuration **************************************
************************************* ***********************************************/


static STATUS SetOfsHttpResponseHeaderRequired(OBJ_TAG object_tag)
{
    STATUS status = NOT_OK;
    OFS_OBJ_PROPERTY obj_property;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
    status = OFSSetObjectProperty(object_tag, &obj_property);

    PRINT_ON_CONDITION((status),(CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                      "SetOfsHttpResponseHeaderRequired",
                      "ERROR !!! while setting Response header required"))

    return status;
}

static STATUS SetOfsObjectTimeout(OBJ_TAG object_tag)
{
    STATUS status = NOT_OK;
    OFS_OBJ_PROPERTY obj_property;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.property.obj_timeout.timeout = HTTP_TIMEOUT;
    obj_property.type = OFS_OBJECT_TIMEOUT;

    status = OFSSetObjectProperty(object_tag, &obj_property);


    PRINT_ON_CONDITION((status),(CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                      "SetOfsObjectTimeout",
                      "ERROR !!! while setting Timeout"))

    return status;
}

static STATUS SetOfsObjectExtraInfo(OBJ_TAG object_tag)
{
    STATUS status = NOT_OK;
    OFS_OBJ_PROPERTY obj_property;

    memset((void *)&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

    obj_property.type = OFS_OBJECT_EXTRA_INFO;
    obj_property.property.obj_extra_info.client_provides_memory = TRUE;

    status = OFSSetObjectProperty(object_tag, &obj_property);



    PRINT_ON_CONDITION((status),(CORE_SEVERITY_NONE,
                           INS_FILE_LINE,
                         "SetOfsObjectExtraInfo",
                         "ERROR !!! while setting Client memory"))

    return status;

}
static STATUS RegisterOfsClient(OBJ_TAG *obj_tag)
{
    STATUS status = NOT_OK;
    status = OfsRegisterClient (Ofs_Server_selection_CB);
    if( OK == status )
    {
        status = OFSCreateObjectTag(obj_tag,Ofs_Server_selection_CB);
    }
    return status;
}

static STATUS SetOfsPropertyforPlayer(OBJ_TAG object_tag)
{
    STATUS status = NOT_OK;
    SETOFSPROPERTY *set_property = f_set_object_property;

    while( NULL != *set_property )
    {
        status = (*set_property)(object_tag);

        if (status != OK)
        {
            HTTP_REQUESTOR_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VodCablePlayerSendHttpRequest",
                             "ERROR !!! while setting OFS property"));
            break;
        }
        set_property++;
    }
    return status;

}



#endif


