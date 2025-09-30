/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include "ctype.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

/* CMCF Includes */
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "memman.h"
#include "dbengine_api.h"

#include "ma_db_api.h"
#include "ma_db_internal.h"
#include "ma_db_diag.h"
#include "ma_db_task.h"
#include "ma_db_read.h"
#include "ma_db.h"
#include "ma_db_cmcf_util.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

extern SYSTEMUTIL_THR_Mutex_t g_ma_db_mutex;

#define MIN(a,b) (a)<(b)?(a):(b)

static MA_DB_STATUS RootContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request, MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS HnContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request, MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS AudioContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request, MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS VideoContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request, MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS AudioTitleContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request, MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS AudioGenreContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS VideoTitleContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS VideoGenreContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,MA_DB_BROWSE_SESSION *browse_session);

static MA_DB_STATUS RootContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS HnContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS AudioContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS VideoContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS AudioTitleContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS AudioGenreContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS VideoTitleContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);
static MA_DB_STATUS VideoGenreContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session);

/* Static containers information */
static MA_DB_CONTAINER_INFO f_root_cont_info = { MA_DB_ROOT_CONT_ID, "-1", MA_DB_CONTAINER_NAME_ROOT,
              MA_DB_CONTAINER_CLASS, MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_ROOT, MA_DB_VIEW_TYPE_INVALID};

static MA_DB_CONTAINER_INFO f_hn_cont_info = { MA_DB_CONTAINER_ID_HN, MA_DB_ROOT_CONT_ID, MA_DB_CONTAINER_NAME_HN,
              MA_DB_CONTAINER_CLASS, MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_HN, MA_DB_VIEW_TYPE_INVALID};

static MA_DB_CONTAINER_INFO f_audio_cont_info = { MA_DB_CONTAINER_ID_AUDIO, MA_DB_CONTAINER_ID_HN, MA_DB_CONTAINER_NAME_AUDIO,
              MA_DB_CONTAINER_CLASS, MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO, MA_DB_VIEW_TYPE_INVALID};

static MA_DB_CONTAINER_INFO f_video_cont_info = { MA_DB_CONTAINER_ID_VIDEO, MA_DB_CONTAINER_ID_HN, MA_DB_CONTAINER_NAME_VIDEO,
              MA_DB_CONTAINER_CLASS, MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO, MA_DB_VIEW_TYPE_INVALID};

static MA_DB_CONTAINER_INFO f_audio_title_cont_info = { MA_DB_CONTAINER_ID_AUDIO_TITLE, MA_DB_CONTAINER_ID_AUDIO, MA_DB_CONTAINER_NAME_AUDIO_TITLE,
              MA_DB_CONTAINER_CLASS, 0 , MA_DB_VIEW_TYPE_INVALID};

static MA_DB_CONTAINER_INFO f_video_title_cont_info = { MA_DB_CONTAINER_ID_VIDEO_TITLE, MA_DB_CONTAINER_ID_VIDEO, MA_DB_CONTAINER_NAME_VIDEO_TITLE,
              MA_DB_CONTAINER_CLASS, 0 , MA_DB_VIEW_TYPE_INVALID};

static MA_DB_CONTAINER_INFO f_audio_genre_cont_info = { MA_DB_CONTAINER_ID_AUDIO_GENRE, MA_DB_CONTAINER_ID_AUDIO, MA_DB_CONTAINER_NAME_AUDIO_GENRE,
              MA_DB_CONTAINER_CLASS, 0 , MA_DB_VIEW_TYPE_INVALID};

static MA_DB_CONTAINER_INFO f_video_genre_cont_info = { MA_DB_CONTAINER_ID_VIDEO_GENRE, MA_DB_CONTAINER_ID_VIDEO, MA_DB_CONTAINER_NAME_VIDEO_GENRE,
              MA_DB_CONTAINER_CLASS, 0 , MA_DB_VIEW_TYPE_INVALID};

/* Container Hierarchy infotmation */
static MA_DB_CONTAINER_INFO f_containers_under_root[MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_ROOT] = {
            { MA_DB_CONTAINER_ID_HN, MA_DB_ROOT_CONT_ID, MA_DB_CONTAINER_NAME_HN,
              MA_DB_CONTAINER_CLASS, MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_HN, MA_DB_VIEW_TYPE_INVALID}
            };
static MA_DB_CONTAINER_INFO f_containers_under_hn[MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_HN] = {
            { MA_DB_CONTAINER_ID_AUDIO, MA_DB_CONTAINER_ID_HN, MA_DB_CONTAINER_NAME_AUDIO,
              MA_DB_CONTAINER_CLASS, MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO, MA_DB_VIEW_TYPE_INVALID},
            { MA_DB_CONTAINER_ID_VIDEO, MA_DB_CONTAINER_ID_HN, MA_DB_CONTAINER_NAME_VIDEO,
              MA_DB_CONTAINER_CLASS, MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO, MA_DB_VIEW_TYPE_INVALID}
            };

static MA_DB_CONTAINER_INFO f_containers_under_audio[MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO] = {
            { MA_DB_CONTAINER_ID_AUDIO_TITLE, MA_DB_CONTAINER_ID_AUDIO, MA_DB_CONTAINER_NAME_AUDIO_TITLE,
              MA_DB_CONTAINER_CLASS, 0, MA_DB_AUDIO_TITLE},
            { MA_DB_CONTAINER_ID_AUDIO_GENRE, MA_DB_CONTAINER_ID_AUDIO, MA_DB_CONTAINER_NAME_AUDIO_GENRE,
              MA_DB_CONTAINER_CLASS, 0, MA_DB_AUDIO_GENRE}
            };

static MA_DB_CONTAINER_INFO f_containers_under_video[MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO] = {
            { MA_DB_CONTAINER_ID_VIDEO_TITLE, MA_DB_CONTAINER_ID_VIDEO, MA_DB_CONTAINER_NAME_VIDEO_TITLE,
              MA_DB_CONTAINER_CLASS, 0, MA_DB_VIDEO_TITLE},
            { MA_DB_CONTAINER_ID_VIDEO_GENRE, MA_DB_CONTAINER_ID_VIDEO, MA_DB_CONTAINER_NAME_VIDEO_GENRE,
              MA_DB_CONTAINER_CLASS, 0, MA_DB_VIDEO_GENRE}
            };


static MA_DB_BROWSE_HANDLER f_browse_cont_handler[] =
{
    {MA_DB_ROOT_CONT_ID, RootContBrowseHandler},
    {MA_DB_CONTAINER_ID_HN, HnContBrowseHandler},
    {MA_DB_CONTAINER_ID_AUDIO, AudioContBrowseHandler},
    {MA_DB_CONTAINER_ID_VIDEO, VideoContBrowseHandler },
    {MA_DB_CONTAINER_ID_AUDIO_TITLE, AudioTitleContBrowseHandler},
    {MA_DB_CONTAINER_ID_AUDIO_GENRE, AudioGenreContBrowseHandler},
    {MA_DB_CONTAINER_ID_VIDEO_TITLE, VideoTitleContBrowseHandler},
    {MA_DB_CONTAINER_ID_VIDEO_GENRE, VideoGenreContBrowseHandler},
    {NULL, NULL}
};

static MA_DB_BROWSE_METADATA_HANDLER f_browse_metadata_handler[] =
{
    {MA_DB_ROOT_CONT_ID , RootContMetadataBrowse},
    {MA_DB_CONTAINER_ID_HN , HnContMetadataBrowse},
    {MA_DB_CONTAINER_ID_AUDIO, AudioContMetadataBrowse},
    {MA_DB_CONTAINER_ID_VIDEO, VideoContMetadataBrowse},
    {MA_DB_CONTAINER_ID_AUDIO_TITLE, AudioTitleContMetadataBrowse},
    {MA_DB_CONTAINER_ID_AUDIO_GENRE, AudioGenreContMetadataBrowse},
    {MA_DB_CONTAINER_ID_VIDEO_TITLE, VideoTitleContMetadataBrowse},
    {MA_DB_CONTAINER_ID_VIDEO_GENRE, VideoGenreContMetadataBrowse},
    {NULL, NULL}
};

/* List of containers from root till the dynamic containers */

static MA_DB_BROWSE_SESSION f_browse_session[MA_DB_MAX_NUM_BROWSE_SESSIONS];

static MA_DB_STATUS RetreiveContObjPropString(MA_DB_PROPERTY_ID property,
                                              MA_DB_UPNP_CDS_CONTAINER *container_obj,
                                              MA_DB_REQUESTED_DATA *data);

static MA_DB_STATUS RetreiveContObjPropLong(MA_DB_PROPERTY_ID property,
                                            MA_DB_UPNP_CDS_CONTAINER *container_obj,
                                            MA_DB_REQUESTED_DATA *data);

static MA_DB_STATUS RetreiveAudioObjPropString(MA_DB_PROPERTY_ID property,
                                               MA_DB_UPNP_CDS_AUDIO_ITEM *audio_item_obj,
                                               MA_DB_REQUESTED_DATA *data);

static MA_DB_STATUS RetreiveAudioObjPropLong(MA_DB_PROPERTY_ID property,MA_DB_UPNP_CDS_AUDIO_ITEM *audio_item_obj, MA_DB_REQUESTED_DATA *data);

static MA_DB_STATUS RetreiveVideoObjPropString(MA_DB_PROPERTY_ID property,MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj, MA_DB_REQUESTED_DATA *data);
static MA_DB_STATUS RetreiveVideoObjPropLong(MA_DB_PROPERTY_ID property,MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj, MA_DB_REQUESTED_DATA *data);
static MA_DB_STATUS RetreiveVideoObjPropBool(MA_DB_PROPERTY_ID property,
                                             MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj,
                                             MA_DB_REQUESTED_DATA *data);

static void FreeObjectList(MA_DB_OBJECT **p_object, MA_DB_ULONG obj_list_size);
static MA_DB_OBJECT **AllocateMemForObjectList(MA_DB_ULONG req_count);
static void Ma_Db_Browse_Event_Handler(uint32_t event, void *payload);
static void Ma_Db_Retreive_Metadata_Ev_Handler(uint32_t event, void *payload);
static void Ma_Db_Get_Obj_list_Event_Handler(uint32_t event, void *payload);
static MA_DB_STATUS Ma_Db_Locate_BrowseSession(MA_DB_RESPONSE_HANDLE session_handle,
                                     MA_DB_BROWSE_SESSION **p_browse_session);
static MA_DB_STATUS Ma_Db_Retrieve_Property_String(MA_DB_OBJECT *p_object,
                                            MA_DB_PROPERTY_ID property,
                                            MA_DB_ULONG prop_instance,
                                            MA_DB_REQUESTED_DATA *data);
static MA_DB_STATUS Ma_Db_Retrieve_Property_Long(MA_DB_OBJECT *p_object,
                                          MA_DB_PROPERTY_ID property,
                                          MA_DB_ULONG prop_instance,
                                          MA_DB_REQUESTED_DATA *data);
static MA_DB_STATUS Ma_Db_Retrieve_Property_Bool(MA_DB_OBJECT *p_object,
                                          MA_DB_PROPERTY_ID property,
                                          MA_DB_ULONG prop_instance,
                                          MA_DB_REQUESTED_DATA *data);
static void FreeObjectData(MA_DB_OBJECT *object);
static MA_DB_BOOL IsBrowseReqParamsValid(MA_DB_BROWSE_REQUEST_PARAMS* request);
static MA_DB_STATUS RetreiveObjectMetadata(MA_DB_BROWSE_SESSION *browse_session,
                                char *column_value, MA_DB_VIEW_TYPE view_type,
                                DBENGINE_API_Callback callback_fn,
                                MA_DB_CALLBACK_INFO *container_callback_info);
static MA_DB_STATUS RetreiveDynamicObjMetadata(MA_DB_BROWSE_METADATA_REQ_PAYLOAD *req_payload,
                                               MA_DB_BROWSE_SESSION *browse_session);


MA_DB_STATUS Ma_Db_Browse(MA_DB_BROWSE_REQUEST_PARAMS* request,
                          MA_DB_RESPONSE* response)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_MESSAGE msg;
    MA_DB_BROWSE_REQ_PAYLOAD *payload = NULL;

    MA_DB_DECLARE_FN();

    payload = (MA_DB_BROWSE_REQ_PAYLOAD *)MA_DB_MALLOC(sizeof(*payload));

    if(NULL != payload)
    {
        memset(payload, 0 , sizeof(*payload));
        payload->request_params = request;
        payload->response_params = response;

        memset(&msg,0,sizeof(msg));

        msg.event = MA_DB_EV_HANDLE_BROWSE;
        msg.handler = Ma_Db_Browse_Event_Handler;
        msg.payload = payload;
        msg.msg_size = sizeof(msg);

        status = Ma_Db_Execute_Sync(&msg);

        if(status == MA_DB_STATUS_OK)
        {
            status = payload->ret_status;
        }
        MA_DB_FREE(payload);
    }
    else
    {
        MA_DB_LOG_ERROR(("Failed to allocate memory !!!"));
    }

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS Ma_Db_Retreive_Metadata(char *object_id, MA_DB_RESPONSE_HANDLE *resp_handle)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_MESSAGE msg;
    MA_DB_BROWSE_METADATA_REQ_PAYLOAD *payload = NULL;

    MA_DB_DECLARE_FN();

    payload = (MA_DB_BROWSE_METADATA_REQ_PAYLOAD *)MA_DB_MALLOC(sizeof(*payload));

    if(NULL != payload)
    {
        memset(payload, 0 , sizeof(*payload));
        payload->object_id = object_id;
        payload->resp_handle = resp_handle;

        memset(&msg,0,sizeof(msg));

        msg.event = MA_DB_EV_HANDLE_BROWSE_METADATA;
        msg.handler = Ma_Db_Retreive_Metadata_Ev_Handler;
        msg.payload = payload;
        msg.msg_size = sizeof(msg);

        status = Ma_Db_Execute_Sync(&msg);

        if(status == MA_DB_STATUS_OK)
        {
            status = payload->ret_status;
        }
        MA_DB_FREE(payload);
    }
    else
    {
        MA_DB_LOG_ERROR(("Failed to allocate memory !!!"));
    }

    MA_DB_FN_EXIT(status);

    return status;
}

MA_DB_STATUS Ma_Db_Get_PropCount (MA_DB_OBJECT_HANDLE obj_handle,
                                  MA_DB_PROPERTY_ID property_id,
                                  MA_DB_ULONG *property_count)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;
    MA_DB_OBJECT *p_object = (MA_DB_OBJECT*)obj_handle;

    if((property_id != MA_DB_PROPERTY_UNDEF) && (NULL != p_object))
    {
        /* Currently multi-valued properties are not supported so return 1 by default */
        *property_count = 1;
        status = MA_DB_STATUS_OK;
    }

    return status;
}

MA_DB_STATUS Ma_Db_Get_Property(MA_DB_OBJECT_HANDLE obj_handle,
                                MA_DB_ULONG indx,
                                MA_DB_ULONG num_of_data,
                                MA_DB_PROPERTY_ID property,
                                MA_DB_REQUESTED_DATA *data)
{
   MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;
   MA_DB_OBJECT *p_object = (MA_DB_OBJECT*)obj_handle;
   ULONG prop_count = 0;
   ULONG resp_indx = 0;

   MA_DB_DECLARE_FN();

   if((indx > 0) || (p_object == NULL))
   {
        /* Currently multi-valued properies are not supported so return failure */
   }
   else
   {
       status = MA_DB_STATUS_OK;

       MA_DB_LOG_INFO(("Property Id passed = %u \n",property));
       switch(property)
       {
           case MA_DB_PROPERTY_OBJ_ID:                          /*@id*/
           case MA_DB_PROPERTY_PARENT_ID:                       /*@parentId*/
           case MA_DB_PROPERTY_TITLE:                           /* dc:title */
           case MA_DB_PROPERTY_CLASS:                           /* upnp:class */
           case MA_DB_PROPERTY_DESCRIPTION:                     /* dc:description */
           case MA_DB_PROPERTY_LONG_DESCRIPTION:                /* upnp:longDescription */
           case MA_DB_PROPERTY_RES:                             /* res */
           case MA_DB_PROPERTY_UPNP_GENRE:                      /* upnp:genre */
           case MA_DB_PROPERTY_PUBLISHER:                       /* dc:publisher */
           case MA_DB_PROPERTY_LANGUAGE:                        /* dc:language */
           case MA_DB_PROPERTY_RELATION:                        /* dc:relation */
           case MA_DB_PROPERTY_RIGHTS:                          /* upnp:rights */
           case MA_DB_PROPERTY_PRODUCER:                        /* upnp:producer */
           case MA_DB_PROPERTY_ACTOR:                           /* upnp:actor */
           case MA_DB_PROPERTY_RES_PROTOCOL_INFO:               /* res@protocolInfo */
           case MA_DB_PROPERTY_RATING:                          /* upnp:rating */
           case MA_DB_PROPERTY_ALBUM_ART_URI:
           case MA_DB_PROPERTY_FRIENDLY_NAME:
           case MA_DB_PROPERTY_EVENT_REF:
           {
               for(prop_count = indx; ((prop_count < (indx + num_of_data)) &&
                                        (status == MA_DB_STATUS_OK)); prop_count++)
               {
                    status = Ma_Db_Retrieve_Property_String(p_object, property,
                                                            prop_count,
                                                            &(data[resp_indx++]));
               }
           }
           break;

           case MA_DB_PROPERTY_RES_DURATION:                    /*res@duration*/
           case MA_DB_PROPERTY_RES_BITRATE:                     /*res@bitrate*/
           case MA_DB_PROPERTY_OBJECT_TYPE:                     /* MA_DB_OBJECT_TYPE */
           case MA_DB_PROPERTY_CHILD_COUNT:                     /* @childcount */
           case MA_DB_PROPERTY_RECORD_STATUS:
           case MA_DB_PROPERTY_CONTENT_STATUS:
           case MA_DB_PROPERTY_BOOKING_TYPE:
           case MA_DB_PROPERTY_BASE_TYPE:
           case MA_DB_PROPERTY_SERIES_ID:
           case MA_DB_PROPERTY_BOOKING_SOURCE:
           {
               for(prop_count = indx; ((prop_count < (indx + num_of_data)) &&
                                        (status == MA_DB_STATUS_OK)); prop_count++)
               {
                    status = Ma_Db_Retrieve_Property_Long(p_object, property,
                                                          prop_count, &(data[resp_indx++]));
                    MA_DB_LOG_INFO(("indx = %u Property value = %lu \n",indx, data[resp_indx-1].ulong_value));
               }
           }
           break;

           case MA_DB_PROPERTY_VIEWED_FLAG:
           {
               for(prop_count = indx; ((prop_count < (indx + num_of_data)) &&
                                        (status == MA_DB_STATUS_OK)); prop_count++)
               {
                    status = Ma_Db_Retrieve_Property_Bool(p_object, property,
                                                          prop_count, &(data[resp_indx++]));
                    MA_DB_LOG_INFO(("indx = %u Property value = %u \n",indx, data[resp_indx-1].bool_value));
               }
           }
           break;

           default:
              break;
       }
   }

   return status;
}

MA_DB_STATUS Ma_Db_DestroyBrowseSession(MA_DB_RESPONSE_HANDLE session_handle)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    ULONG obj_count;

    if(SYSTEMUTIL_THR_MutexLock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to lock on mutex"));
    }
    else
    {
        if(session_handle < MA_DB_MAX_NUM_BROWSE_SESSIONS)
        {
            if(f_browse_session[session_handle].in_use == MA_DB_TRUE)
            {
               /* Free all the memory here */
               for(obj_count=0; obj_count < f_browse_session[session_handle].max_count;
                   obj_count++)
               {
                  FreeObjectData(f_browse_session[session_handle].object_list[obj_count]);
                  MA_DB_FREE(f_browse_session[session_handle].object_list[obj_count]);
               }

               MA_DB_FREE(f_browse_session[session_handle].object_list);

               /* reset all the session info here */
               memset(&f_browse_session[session_handle],0,sizeof(MA_DB_BROWSE_SESSION));
               status = MA_DB_STATUS_OK;
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to unlock on mutex"));
            status = MA_DB_STATUS_FAILED;
        }
    }

    return(status);
}

MA_DB_STATUS Ma_Db_Get_Object_list(MA_DB_OBJ_LIST_REQUEST_INFO *request_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_MESSAGE msg;
    MA_DB_GET_OBJECT_LIST_PAYLOAD *payload = NULL;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_PARAMS(("object_type = %lu num_of_filter_params = %lu request_count = %lu req_indx = %lu",
                      request_info->object_type, request_info->num_of_filter_params,
                      request_info->request_count, request_info->req_indx));

    payload = (MA_DB_GET_OBJECT_LIST_PAYLOAD*)MA_DB_MALLOC(sizeof(*payload));

    if(NULL != payload)
    {
        memset(payload, 0 , sizeof(*payload));
        payload->req_info = request_info;

        msg.event = MA_DB_EV_HANDLE_GET_OBJ_LIST;
        msg.handler = Ma_Db_Get_Obj_list_Event_Handler;
        msg.payload = payload;
        msg.msg_size = sizeof(msg);

        status = Ma_Db_Execute_Sync(&msg);

        if(status == MA_DB_STATUS_OK)
        {
            status = payload->ret_status;
        }
        MA_DB_FREE(payload);
    }
    else
    {
        MA_DB_LOG_ERROR(("Failed to allocate memory !!!"));
    }

    MA_DB_FN_EXIT(status);

    return status;

}

MA_DB_STATUS Ma_Db_Get_ObjCount(MA_DB_RESPONSE_HANDLE resp_handle,
                                MA_DB_ULONG *actual_count,
                                MA_DB_ULONG *total_count)
{
    MA_DB_BROWSE_SESSION *p_browse_session;
    MA_DB_STATUS status;

    MA_DB_DECLARE_FN();

    status = Ma_Db_Locate_BrowseSession(resp_handle, &p_browse_session);
    if(status == MA_DB_STATUS_OK)
    {
        *actual_count = p_browse_session->count;
        *total_count = p_browse_session->total_db_count;
    }
    else
    {
        MA_DB_LOG_ERROR(("Unable to locate the browse session for resp handle %lu",resp_handle));
    }

    return status;
}


MA_DB_STATUS Ma_Db_Get_ObjHandles(MA_DB_RESPONSE_HANDLE resp_handle,
                                  MA_DB_ULONG start_index,
                                  MA_DB_ULONG num_of_object_handles,
                                  MA_DB_OBJECT_HANDLE *object_handle_list)
{
    MA_DB_BROWSE_SESSION *p_browse_session;
    MA_DB_STATUS status;
    MA_DB_ULONG count = 0;
    MA_DB_OBJECT   **object_list = NULL;
    MA_DB_ULONG end_index = 0;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_PARAMS(("resp_handle = %lu start_index = %lu num_ofobj_handles = %lu, object_handle_list =%p ",
                      resp_handle,start_index,num_of_object_handles,object_handle_list));

    status = Ma_Db_Locate_BrowseSession(resp_handle, &p_browse_session);

    if(status == MA_DB_STATUS_OK)
    {
        object_list = p_browse_session->object_list;
        end_index = start_index + num_of_object_handles;

        if((start_index < p_browse_session->count)
            && ((end_index - 1) < p_browse_session->count))
        {
            while(count<num_of_object_handles)
            {
                object_handle_list[count] = (MA_DB_ULONG)object_list[start_index+count];
                count++;
            }
        }
        else
        {
            MA_DB_LOG_ERROR(("Request index and count exceeds max num of objects "));
            status = MA_DB_STATUS_INVALID_ARGUMENTS;
        }
    }

    return status;
}


/****************************************************************************
*
*  \Function Name : PopulateContainerObject
*
*  \brief     Populates the container properties for an object
*
*
*  \param[in/out] p_object - object where the container info is populated
*  \param[in] container_info - Container info which has to be populated in p_object
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/
static MA_DB_STATUS PopulateContainerObject(MA_DB_OBJECT* p_object,
                               MA_DB_CONTAINER_INFO *container_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_DECLARE_FN();

    memset(p_object, 0 , sizeof(MA_DB_OBJECT));
    p_object->type = MA_DB_CDS_CONTAINER;
    p_object->data.cont.searchable = MA_DB_TRUE;
    p_object->data.cont.child_count = container_info->child_count;
    p_object->data.cont.restricted = MA_DB_TRUE;

    if(Ma_Db_Util_Create_Def_SysString((uint8_t *)container_info->container_id,
                                       strlen((char *)container_info->container_id),
                                       &(p_object->data.cont.id)) != MA_DB_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to create systemstring for Container Id"));
        status = MA_DB_STATUS_FAILED;
    }

    if(Ma_Db_Util_Create_Def_SysString((uint8_t *)container_info->parent_container_id,
                                    strlen((char *)container_info->parent_container_id),
                                    &(p_object->data.cont.parent_id)) != MA_DB_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to create systemstring for Container parent_id Id"));
        status = MA_DB_STATUS_FAILED;
    }

    if(Ma_Db_Util_Create_Def_SysString((uint8_t *)container_info->display_name,
                                    strlen((char *)container_info->display_name),
                                    &(p_object->data.cont.title))!= MA_DB_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to create systemstring for Container Title"));
        status = MA_DB_STATUS_FAILED;
    }

    if(Ma_Db_Util_Create_Def_SysString((uint8_t *)container_info->upnp_class,
                                    strlen((char *)container_info->upnp_class),
                                    &(p_object->data.cont.upnp_class)) != MA_DB_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to create systemstring for Container class"));
        status = MA_DB_STATUS_FAILED;
    }

    /* TODO  - How to get the UDN of local device */
    if(Ma_Db_Util_Create_Def_SysString((uint8_t *)MA_DB_LOCAL_AGGREG_SERVER_UDN,
                                    strlen((char *)MA_DB_LOCAL_AGGREG_SERVER_UDN),
                                    &(p_object->data.cont.udn)) != MA_DB_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to create systemstring for UDN "));
        status = MA_DB_STATUS_FAILED;
    }

    return status;
}

/****************************************************************************
*
*  Function Name : PopulateContainers
*
*  \brief     Populates the container objects inside a browse session
*
*
*  \param[in] container_list - Container list to be populated
*  \param[in] cont_list_size - size of container_list
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS PopulateContainers(MA_DB_CONTAINER_INFO *container_list,
                                       MA_DB_ULONG cont_list_size,
                                       MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_OBJECT **p_object = NULL;
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_ULONG container_count = 0;

    MA_DB_DECLARE_FN();

    p_object = AllocateMemForObjectList(cont_list_size);

    if(NULL != p_object)
    {
        for(container_count=0; ((container_count < cont_list_size) && (status == MA_DB_STATUS_OK));
                               container_count++)
        {
          if(p_object[container_count] != NULL)
          {
              status = PopulateContainerObject(p_object[container_count],
                                        &(container_list[container_count]));
          }
        }

        if(status != MA_DB_STATUS_OK)
        {
            FreeObjectList(p_object, cont_list_size);
        }
        else
        {
            browse_session->object_list = p_object;
        }
    }
    return status;
}

/****************************************************************************
*
*  Function Name : RootContBrowseHandler
*
*  \brief     Handles browse request for containers under root container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS RootContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                          MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_DECLARE_FN();

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
        (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        status = PopulateContainers(f_containers_under_root,
                                    MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_ROOT,
                                    browse_session);

        if(status == MA_DB_STATUS_OK)
        {
            browse_session->count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_ROOT;
            browse_session->max_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_ROOT;
            browse_session->total_db_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_ROOT;
        }
    }
    else
    {
        MA_DB_LOG_ERROR(("No items under root so notify the same "));
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;
}

/****************************************************************************
*
*  Function Name : HnContBrowseHandler
*
*  \brief     Handles browse request for containers under HN container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS HnContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                        MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_ULONG request_count = 0;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_DECLARE_FN();

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
       (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        request_count = request->num_requested_items;

        if(request_count > MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_HN)
        {
           request_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_HN;
        }

        status = PopulateContainers(f_containers_under_hn,
                                    request_count,
                                    browse_session);

        if(status == MA_DB_STATUS_OK)
        {
            browse_session->max_count = browse_session->count = request_count;
            browse_session->total_db_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_HN;
        }
    }
    else
    {
        /* return object not found as we don't have any items under Hn */
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;
}

/****************************************************************************
*
*  Function Name : AudioContBrowseHandler
*
*  \brief     Handles browse request for containers under Audio container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS AudioContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                           MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_ULONG request_count = 0;
    MA_DB_ULONG container_count = 0;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    char *count_query = NULL;
    MA_DB_CONTAINER_INFO *cont_info = NULL;

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
       (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        request_count = request->num_requested_items;
        if(request->num_requested_items > MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO)
        {
           request_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO;
        }

        for(container_count=0; container_count < request_count; container_count++)
        {
            cont_info = &f_containers_under_audio[container_count];
            count_query = Ma_Db_Get_Count_Query(cont_info->view_type,
                                                NULL);
            if(NULL != count_query)
            {
                Ma_Db_Get_Count(count_query,
                                (int *)&cont_info->child_count);

                MA_DB_FREE(count_query);
                count_query = NULL;
            }
        }

        status = PopulateContainers(f_containers_under_audio,
                                    MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO,
                                    browse_session);

        if(status == MA_DB_STATUS_OK)
        {
            browse_session->max_count = browse_session->count = request_count;
            browse_session->total_db_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_AUDIO;
        }
    }
    else
    {
        /* return object not found as we don't have any items under Audio */
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;
}

/****************************************************************************
*
*  Function Name : VideoContBrowseHandler
*
*  \brief     Handles browse request for containers under Video container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS VideoContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                           MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_ULONG request_count = 0;
    MA_DB_ULONG container_count = 0;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    char *count_query = NULL;
    MA_DB_CONTAINER_INFO *cont_info = NULL;

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
       (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        request_count = request->num_requested_items;
        if(request_count > MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO)
        {
           request_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO;
        }

        for(container_count=0; container_count < request_count; container_count++)
        {
            cont_info = &f_containers_under_video[container_count];
            count_query = Ma_Db_Get_Count_Query(cont_info->view_type,
                                                NULL);
            if(NULL != count_query)
            {
                Ma_Db_Get_Count(count_query,
                                (int *)&cont_info->child_count);

                MA_DB_FREE(count_query);
                count_query = NULL;
            }
        }

        status = PopulateContainers(f_containers_under_video,
                                    MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO,
                                    browse_session);

        if(status == MA_DB_STATUS_OK)
        {
            browse_session->max_count = browse_session->count = request_count;
            browse_session->total_db_count = MA_DB_MAX_NUM_OF_CONTAINERS_UNDER_VIDEO;
        }
    }
    else
    {
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;
}

/****************************************************************************
*
*  Function Name : AdjustRequestCount
*
*  \brief     adjusts the request count based on the max count configured and the
*             count available in database
*
*
*  \param[in] req_start_indx - start index for the request
*  \param[in] total_db_count - Total count in the database
*  \param[in\out] req_count - request count which shall be updated.
*
*  \return - None
******************************************************************************/

static void AdjustRequestCount(MA_DB_ULONG req_start_indx,
                               MA_DB_ULONG total_db_count,
                               MA_DB_ULONG *req_count)
{
    MA_DB_ULONG req_end_indx = 0;

    req_end_indx = (req_start_indx + (*req_count));

    if(req_start_indx < total_db_count)
    {
        if(req_end_indx > total_db_count)
        {
            *req_count = total_db_count - req_start_indx;
        }
    }
    else
    {
        *req_count = 0;
    }

    if((*req_count) > MAX_DB_OBJECTS_IN_BROWSE_SESSION)
    {
        *req_count = MAX_DB_OBJECTS_IN_BROWSE_SESSION;
    }
}

/****************************************************************************
*
*  Function Name : AllocateMemForObjectList
*
*  \brief     Allocates the memory for the result object list
*
*
*  \param[in] req_count - count of the object list to be allocated
*
*  \return - MA_DB_OBJECT ** - Pointer to the object list allocated
******************************************************************************/

static MA_DB_OBJECT** AllocateMemForObjectList(MA_DB_ULONG req_count)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_ULONG object_indx = 0;
    MA_DB_OBJECT **object_list = NULL;
    MA_DB_ULONG req_size = 0;

    MA_DB_DECLARE_FN();

    req_size = (req_count * sizeof(MA_DB_OBJECT *));
    object_list = (MA_DB_OBJECT **) MA_DB_MALLOC(req_size);
    if(NULL == object_list)
    {
        MA_DB_LOG_ERROR(("Memory allocation failed \n"));
        status = MA_DB_STATUS_BUFFER_FULL;
    }
    else
    {
        memset(object_list, 0 , req_size);

        for(object_indx = 0; ((object_indx < req_count) &&
                              (status == MA_DB_STATUS_OK)); object_indx++)
        {
            object_list[object_indx] = (MA_DB_OBJECT *) MA_DB_MALLOC(sizeof(MA_DB_OBJECT));
            if(NULL != object_list[object_indx])
            {
                memset(object_list[object_indx], 0, sizeof(MA_DB_OBJECT));
            }
            else
            {
                MA_DB_LOG_ERROR(("Memory allocation failed \n"));
                status = MA_DB_STATUS_BUFFER_FULL;
                break;
            }
        }

        if(status != MA_DB_STATUS_OK)
        {
            FreeObjectList(object_list, req_count);
        }
    }

   MA_DB_FN_EXIT(status);

   return object_list;
}

/****************************************************************************
*
*  Function Name : FreeObjectList
*
*  \brief     Frees the memory for the result object list
*
*
*  \param[in] p_object - object list to be released
*  \param[in] obj_list_size - Size of object list
*  \return
******************************************************************************/

static void FreeObjectList(MA_DB_OBJECT **p_object, MA_DB_ULONG obj_list_size)
{
    MA_DB_ULONG object_indx = 0;

    for(object_indx=0 ; object_indx<obj_list_size; object_indx++)
    {
        if(p_object[object_indx] != NULL)
        {
            MA_DB_FREE(p_object[object_indx]);
        }
    }
    MA_DB_FREE(p_object);
}

/****************************************************************************
*
*  Function Name : GenerateDynamicContainers
*
*  \brief     Generates dynamic containers based on the request parameters
*
*
*  \param[in] request - request parameters stating container ID , req count etc
*  \param[in\out] browse_session - browse session where the results are updated
*  \param[in] view_type - View type identifies the column on which the containers are gererated
*  \param[in] column_value - value of the column to be used along with view_type to be used if
*                            request is for a particular container
*  \param[in] callback_fn - database callback function which shall be called for returning the results
*
*  \return - MA_DB_OBJECT ** - Pointer to the object list allocated
******************************************************************************/

static MA_DB_STATUS GenerateDynamicContainers(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                              MA_DB_BROWSE_SESSION *browse_session,
                                              MA_DB_VIEW_TYPE view_type,
                                              char *column_value,
                                              DBENGINE_API_Callback callback_fn)
{
    MA_DB_ULONG request_count = 0;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_OBJECT **p_object = NULL;
    char *query_str = NULL;
    MA_DB_ULONG query_str_len = 0;
    MA_DB_CALLBACK_INFO container_callback_info;
    MA_DB_ULONG total_db_count = 0;
    char *count_query = NULL;

    MA_DB_DECLARE_FN();

    do
    {
        /* Get the SQL query for the request */
        status = Ma_Db_Get_Query(request, view_type, column_value,
                                 &query_str, &query_str_len);

        if(MA_DB_STATUS_OK != status)
        {
            MA_DB_LOG_ERROR(("Ma_Db_Get_Query failed !!!"));
            break;
        }

        /* Get the count to know the no. of results available in DB */
        count_query = Ma_Db_Get_Count_Query(view_type,
                                            column_value);
        if(NULL == count_query)
        {
            MA_DB_LOG_ERROR(("Ma_Db_Get_Count_Query failed !!!"));
            break;
        }

        status = Ma_Db_Get_Count(count_query,
                        (int *)&total_db_count);

        if(MA_DB_STATUS_OK != status)
        {
            MA_DB_LOG_ERROR(("Ma_Db_Get_Count failed !!!"));
            break;
        }

        MA_DB_LOG_INFO(("Total DB count = %lu",total_db_count));

        if(total_db_count > 0)
        {
            request_count = request->num_requested_items;
            AdjustRequestCount(request->starting_index,
                               total_db_count, &request_count);

            MA_DB_LOG_INFO(("Adjusted request count  = %lu",request_count));

            p_object = AllocateMemForObjectList(request_count);

            if(NULL != p_object)
            {
                browse_session->total_db_count = total_db_count;
                browse_session->max_count = request_count;
                browse_session->object_list = p_object;

                /* Initialize the container callback related info */
                memset(&container_callback_info, 0, sizeof(MA_DB_CALLBACK_INFO));
                container_callback_info.column_type = view_type;
                strncpy(container_callback_info.parent_ID, request->id.data,
                        MA_DB_MAX_STR_LEN);
                container_callback_info.p_results = browse_session;

                status = Ma_Db_ExecuteQuery(query_str,
                                            callback_fn,
                                            (void *)&container_callback_info);
            }
        }
    }while(0);
    /* execute and get the results */

    if(query_str != NULL)
    {
        MA_DB_FREE(query_str);
    }

    if(count_query)
    {
        MA_DB_FREE(count_query);
    }

    if(status != MA_DB_STATUS_OK)
    {
        FreeObjectList(p_object, request_count);
    }

    return status;
}

/****************************************************************************
*
*  Function Name : AudioTitleContBrowseHandler
*
*  \brief     Handles browse request for containers under /hn/Audio/Title container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS AudioTitleContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                                MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_VIEW_TYPE view_type = MA_DB_AUDIO_TITLE;

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
       (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        status = GenerateDynamicContainers(request, browse_session,
                                           view_type, NULL, container_query_callback);
    }
    else
    {
        /* No items are supported under Audio_Title container */
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;
}

/****************************************************************************
*
*  Function Name : AudioGenreContBrowseHandler
*
*  \brief     Handles browse request for containers under /hn/Audio/Genre container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS AudioGenreContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                                MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_VIEW_TYPE view_type = MA_DB_AUDIO_GENRE;

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
       (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        status = GenerateDynamicContainers(request,browse_session,
                                          view_type, NULL, container_query_callback);
    }
    else
    {
        /* No items are supported under Audio_Title container */
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;

}

/****************************************************************************
*
*  Function Name : VideoTitleContBrowseHandler
*
*  \brief     Handles browse request for containers under /hn/Video/Title container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS VideoTitleContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                                MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_VIEW_TYPE view_type = MA_DB_VIDEO_TITLE;

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
       (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        status = GenerateDynamicContainers(request, browse_session,
                                          view_type, NULL, container_query_callback);
    }
    else
    {
        /* No items are supported under Audio_Title container */
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;

}

/****************************************************************************
*
*  Function Name : VideoGenreContBrowseHandler
*
*  \brief     Handles browse request for containers under /hn/Video/Genre container
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS VideoGenreContBrowseHandler(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                                MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_VIEW_TYPE view_type = MA_DB_VIDEO_GENRE;

    if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
       (request->resp_type == MA_DB_RESP_TYPE_BOTH))
    {
        status = GenerateDynamicContainers(request, browse_session,
                                           view_type, NULL, container_query_callback);
    }
    else
    {
        /* No items are supported under Audio_Title container */
        status = MA_DB_STATUS_OBJECT_NOT_FOUND;
    }

    return status;

}

/****************************************************************************
*
*  Function Name : BrowseDynamicContainer
*
*  \brief     Handles browse request for containers under static containers
*
*
*  \param[in] request - request parameteres for the
*  \param[in\out] browse_session - browse session where the container list is populated
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS BrowseDynamicContainer(MA_DB_BROWSE_REQUEST_PARAMS* request,
                                           MA_DB_BROWSE_SESSION *browse_session)
{

    char *leaf_token = NULL;
    MA_DB_VIEW_TYPE view_type = MA_DB_VIEW_TYPE_INVALID;
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    char *object_id = NULL;
    MA_DB_CALLBACK_INFO container_callback_info;
    DBENGINE_API_Callback callback_fn = NULL;

    MA_DB_DECLARE_FN();

    memset(&container_callback_info, 0 , sizeof(container_callback_info));

    if((leaf_token = strstr(request->id.data,MA_DB_CONTAINER_ID_AUDIO_GENRE) )!= NULL)
    {
        view_type = MA_DB_AUDIO_GENRE;
        callback_fn = audio_query_callback;
        leaf_token+=strlen((char *)MA_DB_CONTAINER_ID_AUDIO_GENRE);
    }
    else if((leaf_token = strstr(request->id.data,MA_DB_CONTAINER_ID_AUDIO_TITLE))!= NULL)
    {
        view_type = MA_DB_AUDIO_TITLE;
        callback_fn = audio_query_callback;
        leaf_token+=strlen((char *)MA_DB_CONTAINER_ID_AUDIO_TITLE);
    }
    else if((leaf_token = strstr(request->id.data,MA_DB_CONTAINER_ID_VIDEO_GENRE)) != NULL)
    {
        view_type = MA_DB_VIDEO_GENRE;
        callback_fn = video_query_callback;
        leaf_token+=strlen((char *)MA_DB_CONTAINER_ID_VIDEO_GENRE);
    }
    else if((leaf_token = strstr(request->id.data,MA_DB_CONTAINER_ID_VIDEO_TITLE)) != NULL)
    {
        view_type = MA_DB_VIDEO_TITLE;
        callback_fn = video_query_callback;
        leaf_token+=strlen((char *)MA_DB_CONTAINER_ID_VIDEO_TITLE);
    }
    else
    {
        MA_DB_LOG_ERROR(("Unknown token %s  ",request->id.data));
        status = MA_DB_STATUS_INVALID_ARGUMENTS;
    }

    if((status == MA_DB_STATUS_OK) && (NULL != leaf_token))
    {
        object_id = (char *)MA_DB_MALLOC(strlen(leaf_token) + 1);
        if(NULL == object_id)
        {
            MA_DB_LOG_ERROR(("Memory Allocation failed !!!"));
        }
        else
        {
            strcpy(object_id, leaf_token);
            status = GenerateDynamicContainers(request, browse_session,
                                               view_type, object_id , callback_fn);
            MA_DB_FREE(object_id);
        }
    }

    return status;
}

/****************************************************************************
*
*  Function Name : PopulateStaticContainerInfo
*
*  \brief     Populates the information of a static container in a browse session object
*             The memory for object is allocated
*
*  \param[in\out] browse_session - browse session where the container list is populated
*  \param[in\out] cont_info - container info which has to be populated in browse session object
*
*  \return MA_DB_STATUS_OK - On success
*          MA_DB_STATUS_FAILED - On failure
******************************************************************************/

static MA_DB_STATUS PopulateStaticContainerInfo(MA_DB_BROWSE_SESSION *browse_session,
                                                MA_DB_CONTAINER_INFO *cont_info)
{
    MA_DB_OBJECT **p_object = NULL;
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    p_object = AllocateMemForObjectList(1);
    if(NULL != p_object)
    {
        memset(p_object[0], 0 , sizeof(MA_DB_OBJECT));

        p_object[0]->type = MA_DB_CDS_CONTAINER;
        p_object[0]->data.cont.child_count = cont_info->child_count;
        p_object[0]->data.cont.restricted = MA_DB_TRUE;
        p_object[0]->data.cont.searchable = MA_DB_TRUE;

        if(Ma_Db_Util_Create_Def_SysString((uint8_t *)cont_info->container_id,
                strlen((char *)cont_info->container_id),
               &(p_object[0]->data.cont.id)) != MA_DB_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to create systemstring for Container Id"));
        }

        if(Ma_Db_Util_Create_Def_SysString((uint8_t *)cont_info->parent_container_id,
                strlen((char *)cont_info->parent_container_id),
                &(p_object[0]->data.cont.parent_id)) != MA_DB_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to create systemstring for Container parent_id Id"));
        }

        if(Ma_Db_Util_Create_Def_SysString((uint8_t *)cont_info->display_name,
                    strlen((char *)cont_info->display_name),
                    &(p_object[0]->data.cont.title)) != MA_DB_STATUS_OK)
        {
           MA_DB_LOG_ERROR(("Failed to create systemstring for Container Title"));
        }

        if(Ma_Db_Util_Create_Def_SysString((uint8_t *)cont_info->upnp_class,
            strlen((char *)cont_info->upnp_class),
            &(p_object[0]->data.cont.upnp_class)) != MA_DB_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to create systemstring for Container class"));
        }

        browse_session->count = 1;
        browse_session->max_count = 1;
        browse_session->total_db_count = 1;
        browse_session->object_list = p_object;
    }
    else
    {
        status = MA_DB_STATUS_FAILED;
        MA_DB_LOG_ERROR(("Memory Allocation failed !!!"));
    }

    return status;
}


static MA_DB_STATUS RootContMetadataBrowse(char *obj_id,
                                           MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;
    status = PopulateStaticContainerInfo(browse_session,
                                         &f_root_cont_info);

    return status;
}

static MA_DB_STATUS HnContMetadataBrowse(char *obj_id,
                                         MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;

    status = PopulateStaticContainerInfo(browse_session, &f_hn_cont_info);

    return status;
}

static MA_DB_STATUS AudioContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;

    status = PopulateStaticContainerInfo(browse_session, &f_audio_cont_info);
    return status;
}

static MA_DB_STATUS VideoContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;

    status = PopulateStaticContainerInfo(browse_session, &f_video_cont_info);

    return status;
}

static MA_DB_STATUS AudioTitleContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;
    ULONG child_count = 0;
    char *count_query = NULL;

    count_query = Ma_Db_Get_Count_Query(MA_DB_AUDIO_TITLE,
                                        NULL);
    if(NULL != count_query)
    {
        status = Ma_Db_Get_Count(count_query,
                        (int *)&child_count);

        MA_DB_FREE(count_query);
        count_query = NULL;
    }

    f_audio_title_cont_info.child_count = child_count;
    status = PopulateStaticContainerInfo(browse_session, &f_audio_title_cont_info);

    return status;
}

static MA_DB_STATUS AudioGenreContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;
    ULONG child_count = 0;
    char *count_query = NULL;

    count_query = Ma_Db_Get_Count_Query(MA_DB_AUDIO_GENRE,
                                        NULL);
    if(NULL != count_query)
    {
        status = Ma_Db_Get_Count(count_query,
                        (int *)&child_count);

        MA_DB_FREE(count_query);
        count_query = NULL;
    }

    f_audio_genre_cont_info.child_count = child_count;
    status = PopulateStaticContainerInfo(browse_session, &f_audio_genre_cont_info);

    return status;
}

static MA_DB_STATUS VideoTitleContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;
    ULONG child_count = 0;
    char *count_query = NULL;

    count_query = Ma_Db_Get_Count_Query(MA_DB_VIDEO_TITLE,
                                        NULL);
    if(NULL != count_query)
    {
        status = Ma_Db_Get_Count(count_query,
                        (int *)&child_count);

        MA_DB_FREE(count_query);
        count_query = NULL;
    }

    f_video_title_cont_info.child_count = child_count;
    status = PopulateStaticContainerInfo(browse_session, &f_video_title_cont_info);

    return status;
}

static MA_DB_STATUS VideoGenreContMetadataBrowse(char *obj_id,MA_DB_BROWSE_SESSION *browse_session)
{
    MA_DB_STATUS status;
    ULONG child_count = 0;

    char *count_query = NULL;

    count_query = Ma_Db_Get_Count_Query(MA_DB_VIDEO_GENRE,
                                        NULL);
    if(NULL != count_query)
    {
        status = Ma_Db_Get_Count(count_query,
                                (int *)&child_count);

        MA_DB_FREE(count_query);
        count_query = NULL;
    }

    f_video_genre_cont_info.child_count = child_count;
    status = PopulateStaticContainerInfo(browse_session, &f_video_genre_cont_info);

    return status;
}


/****************************************************************************
*
*  Function Name : Ma_Db_GetFreeBrowseSession
*
******************************************************************************/
/*!
*  \brief Gets the available browse session
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static MA_DB_STATUS Ma_Db_GetFreeBrowseSession(MA_DB_BROWSE_SESSION **p_browse_session,
                                               MA_DB_RESPONSE_HANDLE *session_handle)
{
    MA_DB_STATUS status = MA_DB_STATUS_CONFIG_FAILURE;
    MA_DB_RESPONSE_HANDLE sess_index = 0U;

    if(SYSTEMUTIL_THR_MutexLock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to lock on mutex"));
    }
    else
    {
        for(sess_index = 0;sess_index < MA_DB_MAX_NUM_BROWSE_SESSIONS; sess_index++)
        {
            /* find the first available slot */
            if(f_browse_session[sess_index].in_use == MA_DB_FALSE)
            {
                f_browse_session[sess_index].in_use = MA_DB_TRUE;
                *p_browse_session = &f_browse_session[sess_index];
                *session_handle = sess_index;
                status = MA_DB_STATUS_OK;
                break;
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to unlock on mutex"));
            status = MA_DB_STATUS_CONFIG_FAILURE;
        }
    }

    return(status);
}

/****************************************************************************
*
*  Function Name : Ma_Db_Locate_BrowseSession
*
******************************************************************************/
/*!
*  \brief Locate the browse session and its details
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static MA_DB_STATUS Ma_Db_Locate_BrowseSession(MA_DB_RESPONSE_HANDLE session_handle,
                                               MA_DB_BROWSE_SESSION **p_browse_session)
{
    MA_DB_STATUS status = MA_DB_STATUS_CONFIG_FAILURE;

    if(SYSTEMUTIL_THR_MutexLock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to lock on mutex"));
    }
    else
    {
        /* Map session handle to the session index */
        if(f_browse_session[session_handle].in_use == MA_DB_TRUE)
        {
            *p_browse_session = &f_browse_session[session_handle];
            status = MA_DB_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to unlock on mutex"));
            status = MA_DB_STATUS_CONFIG_FAILURE;
        }
    }

    return(status);
}

static MA_DB_STATUS RetreiveObjectMetadata(MA_DB_BROWSE_SESSION *browse_session,
                                char *column_value, MA_DB_VIEW_TYPE view_type,
                                DBENGINE_API_Callback callback_fn,
                                MA_DB_CALLBACK_INFO *container_callback_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_OBJECT **p_object = NULL;
    char *query_str = NULL;
    MA_DB_ULONG query_str_len = 0;
    MA_DB_BROWSE_REQUEST_PARAMS request_params;

    MA_DB_DECLARE_FN();

    p_object = AllocateMemForObjectList(1);

    if(NULL != p_object)
    {
        memset(p_object[0], 0, sizeof(MA_DB_OBJECT));
        browse_session->total_db_count = 0;
        browse_session->max_count = 1;
        browse_session->object_list = p_object;

        request_params.num_requested_items = 1;
        request_params.starting_index = 0;

        /* execute and get the results */
        status = Ma_Db_Get_Query(&request_params, view_type,
                        column_value, &query_str,
                        &query_str_len);

        if(status == MA_DB_STATUS_OK)
        {
            status = Ma_Db_ExecuteQuery(query_str, callback_fn,
                                        (void *)container_callback_info);

            if(status != MA_DB_STATUS_OK)
            {
               FreeObjectList(p_object, 1);
            }
        }
        else
        {
            MA_DB_LOG_ERROR(("Ma_Db_Get_Query falied with status = %d",status));
            FreeObjectList(p_object, 1);
        }
    }
    else
    {
        MA_DB_LOG_ERROR(("Memory Allocation failed !!!"));
    }
    return status;
}


static MA_DB_STATUS Ma_Db_Retrieve_Property_String(MA_DB_OBJECT *p_object,
                                            MA_DB_PROPERTY_ID property,
                                            MA_DB_ULONG prop_instance,
                                            MA_DB_REQUESTED_DATA *data)
{
  MA_DB_UPNP_CDS_CONTAINER *container_obj;
  MA_DB_UPNP_CDS_AUDIO_ITEM *audio_item_obj;
  MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj;
  MA_DB_STATUS status = MA_DB_STATUS_OK;

  MA_DB_DECLARE_FN();

  container_obj = NULL;
  audio_item_obj = NULL;
  video_item_obj = NULL;


  /* prop_instance Should be handled when multivalued properties are supported */
  if(prop_instance == 0)
  {
      switch(p_object->type)
      {
         case MA_DB_CDS_CONTAINER:
              container_obj = (MA_DB_UPNP_CDS_CONTAINER *) &(p_object->data.cont);
              status = RetreiveContObjPropString(property, container_obj, data);
              break;

         case MA_DB_CDS_AUDIO_ITEM:
              audio_item_obj = (MA_DB_UPNP_CDS_AUDIO_ITEM *) &(p_object->data.audio_item);
              status = RetreiveAudioObjPropString(property, audio_item_obj, data);
              break;

         case MA_DB_CDS_VIDEO_ITEM:
              video_item_obj = (MA_DB_UPNP_CDS_VIDEO_ITEM *) &(p_object->data.video_item);
              status = RetreiveVideoObjPropString(property, video_item_obj, data);
              break;

         default:
             MA_DB_LOG_ERROR(("Invalid object type passed %u \n",p_object->type));
             status = MA_DB_STATUS_INVALID_ARGUMENTS;
              break;

      }
  }

  return status;
}

static MA_DB_STATUS Ma_Db_Retrieve_Property_Long(MA_DB_OBJECT *p_object,
                                          MA_DB_PROPERTY_ID property,
                                          MA_DB_ULONG prop_instance,
                                          MA_DB_REQUESTED_DATA *data)
{
  MA_DB_UPNP_CDS_CONTAINER *container_obj;
  MA_DB_UPNP_CDS_AUDIO_ITEM *audio_item_obj;
  MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj;
  MA_DB_STATUS status = MA_DB_STATUS_FAILED;
  container_obj = NULL;
  audio_item_obj = NULL;
  video_item_obj = NULL;

  MA_DB_DECLARE_FN();

  /* prop_instance Should be handled when multivalued properties are supported */
  if(prop_instance == 0)
  {
      switch(p_object->type)
      {
         case MA_DB_CDS_CONTAINER:
              container_obj = (MA_DB_UPNP_CDS_CONTAINER *) &(p_object->data.cont);
              status = RetreiveContObjPropLong(property, container_obj, data);
               break;
         case MA_DB_CDS_AUDIO_ITEM:
              audio_item_obj = (MA_DB_UPNP_CDS_AUDIO_ITEM *) &(p_object->data.audio_item);
              status = RetreiveAudioObjPropLong(property, audio_item_obj, data);
              break;
         case MA_DB_CDS_VIDEO_ITEM:
              video_item_obj = (MA_DB_UPNP_CDS_VIDEO_ITEM *) &(p_object->data.video_item);
              status = RetreiveVideoObjPropLong(property, video_item_obj, data);
              break;
         default:
              MA_DB_LOG_ERROR(("Invalid object type passed %u \n",p_object->type));
              status = MA_DB_STATUS_INVALID_ARGUMENTS;
              break;
      }
  }

  return status;
}

static MA_DB_STATUS Ma_Db_Retrieve_Property_Bool(MA_DB_OBJECT *p_object,
                                            MA_DB_PROPERTY_ID property,
                                            MA_DB_ULONG prop_instance,
                                            MA_DB_REQUESTED_DATA *data)
{
    MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    video_item_obj = NULL;

    MA_DB_DECLARE_FN();

    /* prop_instance Should be handled when multivalued properties are supported */
    if(prop_instance == 0)
    {
        switch(p_object->type)
        {
           case MA_DB_CDS_VIDEO_ITEM:
                video_item_obj = (MA_DB_UPNP_CDS_VIDEO_ITEM *) &(p_object->data.video_item);
                status = RetreiveVideoObjPropBool(property, video_item_obj, data);
                break;

           default:
                MA_DB_LOG_ERROR(("Invalid object type passed %u \n",p_object->type));
                status = MA_DB_STATUS_INVALID_ARGUMENTS;
                break;
        }
    }

    return status;

}

static MA_DB_STATUS GetPropertyString(SYSTEMSTRING_Handle handle,
                                      MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_DECLARE_FN();

    if(data->string.string_type == MA_DB_STRING_TYPE_SYSTEM_STRING)
    {
        data->string.string_data.system_string = handle;
        status = MA_DB_STATUS_OK;
    }
    else if(data->string.string_type == MA_DB_STRING_TYPE_PLAIN_STRING)
    {
        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(handle,
                                          SYSTEMSTRING_ENCODING_UNCHANGED,
                                          data->string.string_data.plain_string.string_len,
                                          (uint32_t*)(&data->string.string_data.plain_string.string_len),
                                          (uint8_t*)data->string.string_data.plain_string.pString))
        {
            status = MA_DB_STATUS_OK;
            MA_DB_LOG_INFO(("Property Value = %s \n",
                            data->string.string_data.plain_string.pString));
        }
        else
        {
            MA_DB_LOG_ERROR(("SYSTEMSTRING_GetBytes failed "));
        }
    }
    return status;
}

static MA_DB_STATUS RetreiveContObjPropString(MA_DB_PROPERTY_ID property,
                                MA_DB_UPNP_CDS_CONTAINER *container_obj,
                                MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    MA_DB_DECLARE_FN();

    switch(property)
    {
         case MA_DB_PROPERTY_OBJ_ID:
         {
             handle = container_obj->id;
         }
         break;
         case MA_DB_PROPERTY_PARENT_ID:
         {
             handle = container_obj->parent_id;
         }
         break;
         case MA_DB_PROPERTY_TITLE:                           /* dc:title */
         {
            handle = container_obj->title;
         }
         break;
         case MA_DB_PROPERTY_CLASS:
         {
            handle = container_obj->upnp_class;
         }
         break;

        default:
            status = MA_DB_STATUS_INVALID_ARGUMENTS;
            MA_DB_LOG_ERROR(("Invalid property passed %u \n",property));
            break;
    }

    if(SYSTEMSTRING_NULL_HANDLE != handle)
    {
        status = GetPropertyString(handle, data);
    }

    return status;
}

static MA_DB_STATUS RetreiveContObjPropLong(MA_DB_PROPERTY_ID property,
                            MA_DB_UPNP_CDS_CONTAINER *container_obj,
                            MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    switch(property)
    {
        case MA_DB_PROPERTY_OBJECT_TYPE:
        {
            data->ulong_value = (MA_DB_ULONG)MA_DB_CDS_CONTAINER;
        }
        break;

        case MA_DB_PROPERTY_CHILD_COUNT:
        {
            data->ulong_value = container_obj->child_count;
        }
        break;

        default:
            MA_DB_LOG_ERROR(("Invalid property passed %u \n",property));
            status = MA_DB_STATUS_INVALID_ARGUMENTS;
            break;
    }
    return status;
}


static MA_DB_STATUS RetreiveAudioObjPropString(MA_DB_PROPERTY_ID property,
                                MA_DB_UPNP_CDS_AUDIO_ITEM *audio_item_obj,
                                MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    MA_DB_DECLARE_FN();

    switch(property)
    {
          case MA_DB_PROPERTY_OBJ_ID:
          {
             handle = audio_item_obj->id;
          }
          break;
          case MA_DB_PROPERTY_PARENT_ID:
          {
             handle = audio_item_obj->parent_id;
          }
          break;
          case MA_DB_PROPERTY_TITLE:                           /* dc:title */
          {
            handle = audio_item_obj->title;
          }
          break;
          case MA_DB_PROPERTY_CLASS:
          {
             handle = audio_item_obj->upnp_class;
          }
          break;
          case MA_DB_PROPERTY_RES:
          {
             handle = audio_item_obj->res;
          }
          break;

          case MA_DB_PROPERTY_ALBUM_ART_URI:
          {
             handle = audio_item_obj->album_art_uri;
          }
          break;

          case MA_DB_PROPERTY_UPNP_GENRE:
          {
             handle = audio_item_obj->genre;
          }
          break;
          case MA_DB_PROPERTY_DESCRIPTION:
          {
             handle = audio_item_obj->description;
          }
          break;
          case MA_DB_PROPERTY_LONG_DESCRIPTION:
          {
              handle = audio_item_obj->long_description;
          }
          break;

          case MA_DB_PROPERTY_RES_PROTOCOL_INFO:
          {
              handle = audio_item_obj->protocol_info;
          }
          break;

          case MA_DB_PROPERTY_RATING:
          {
            handle = audio_item_obj->rating;
          }
          break;

          default:
               status = MA_DB_STATUS_INVALID_ARGUMENTS;
               MA_DB_LOG_ERROR(("Invalid property passed %u \n",property));
               break;
    }

    if(SYSTEMSTRING_NULL_HANDLE != handle)
    {
        status = GetPropertyString(handle, data);
    }

   return status;
}

static MA_DB_STATUS RetreiveAudioObjPropLong(MA_DB_PROPERTY_ID property,
                                MA_DB_UPNP_CDS_AUDIO_ITEM *audio_item_obj,
                                MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    switch(property)
    {
        case MA_DB_PROPERTY_RES_DURATION:
        {
            data->ulong_value = audio_item_obj->duration;
        }
        break;

        case MA_DB_PROPERTY_RES_BITRATE:
        {
            data->ulong_value = audio_item_obj->bitrate;
        }
        break;

        case MA_DB_PROPERTY_OBJECT_TYPE:
        {
            data->ulong_value = (MA_DB_ULONG)MA_DB_CDS_AUDIO_ITEM;
        }
        break;

        default:
            MA_DB_LOG_ERROR(("Invalid property passed %u \n",property));
            status = MA_DB_STATUS_INVALID_ARGUMENTS;
            break;
    }

    return status;
}

static MA_DB_STATUS RetreiveVideoObjPropString(MA_DB_PROPERTY_ID property,
                            MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj,
                            MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    MA_DB_DECLARE_FN();

    switch(property)
    {
        case MA_DB_PROPERTY_OBJ_ID:
        {
            handle = video_item_obj->id;
        }
        break;
        case MA_DB_PROPERTY_PARENT_ID:
        {
            handle = video_item_obj->parent_id;
        }
        break;
        case MA_DB_PROPERTY_TITLE:                           /* dc:title */
        {
            handle = video_item_obj->title;
        }
        break;
        case MA_DB_PROPERTY_CLASS:
        {
            handle = video_item_obj->upnp_class;
        }
        break;
        case MA_DB_PROPERTY_RES:
        {
            handle = video_item_obj->res;
        }
        break;

        case MA_DB_PROPERTY_ALBUM_ART_URI:
        {
            handle = video_item_obj->album_art_uri;
        }
        break;
        case MA_DB_PROPERTY_UPNP_GENRE:
        {
            handle = video_item_obj->genre;
        }
        break;
        case MA_DB_PROPERTY_DESCRIPTION:
        {
            handle = video_item_obj->description;
        }
        break;
        case MA_DB_PROPERTY_LONG_DESCRIPTION:
        {
            handle = video_item_obj->long_description;
        }
        break;

        case MA_DB_PROPERTY_ACTOR:
        {
            handle = video_item_obj->actor;
        }
        break;

        case MA_DB_PROPERTY_RES_PROTOCOL_INFO:
        {
            handle = video_item_obj->protocol_info;
        }
        break;

        case MA_DB_PROPERTY_RATING:
        {
            handle = video_item_obj->rating;
        }
        break;

        case MA_DB_PROPERTY_FRIENDLY_NAME:
        {
            handle = video_item_obj->friendly_name;
        }
        break;

        case MA_DB_PROPERTY_EVENT_REF:
        {
            handle = video_item_obj->event_ref;
        }
        break;

        default:
            status = MA_DB_STATUS_INVALID_ARGUMENTS;
            MA_DB_LOG_ERROR(("Invalid property passed %u \n",property));
            break;
    }

    if(SYSTEMSTRING_NULL_HANDLE != handle)
    {
        status = GetPropertyString(handle, data);
    }

   return status;
}

static MA_DB_STATUS RetreiveVideoObjPropLong(MA_DB_PROPERTY_ID property,
                           MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj,
                           MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    switch(property)
    {
        case MA_DB_PROPERTY_RES_DURATION:
        {
            data->ulong_value = video_item_obj->duration;
        }
        break;

        case MA_DB_PROPERTY_RES_BITRATE:
        {
            data->ulong_value = video_item_obj->bitrate;
        }
        break;

        case MA_DB_PROPERTY_OBJECT_TYPE:
        {
            data->ulong_value = (MA_DB_ULONG)MA_DB_CDS_VIDEO_ITEM;
        }
        break;

        case MA_DB_PROPERTY_RECORD_STATUS:
        {
            data->ulong_value = (MA_DB_ULONG)video_item_obj->rec_status;
        }
        break;

        case MA_DB_PROPERTY_CONTENT_STATUS:
        {
            data->ulong_value = (MA_DB_ULONG)video_item_obj->content_status;
        }
        break;

        case MA_DB_PROPERTY_BOOKING_TYPE:
        {
            data->ulong_value = (MA_DB_ULONG)video_item_obj->booking_type;
        }
        break;

        case MA_DB_PROPERTY_BASE_TYPE:
        {
            data->ulong_value = (MA_DB_ULONG)video_item_obj->base_type;
        }
        break;

        case MA_DB_PROPERTY_SERIES_ID:
        {
            data->ulong_value = video_item_obj->seriesid;
        }
        break;

        case MA_DB_PROPERTY_BOOKING_SOURCE:
        {
            data->ulong_value = (MA_DB_ULONG)video_item_obj->booking_source;
        }
        break;

        default:
            MA_DB_LOG_ERROR(("Invalid property passed %u \n",property));
            status = MA_DB_STATUS_INVALID_ARGUMENTS;
            break;
    }

    return status;
}

static MA_DB_STATUS RetreiveVideoObjPropBool(MA_DB_PROPERTY_ID property,
                           MA_DB_UPNP_CDS_VIDEO_ITEM *video_item_obj,
                           MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    switch(property)
    {
        case MA_DB_PROPERTY_VIEWED_FLAG:
        {
            data->bool_value = video_item_obj->viewed_flag;
        }
        break;

        default:
            MA_DB_LOG_ERROR(("Invalid property passed %u \n",property));
            status = MA_DB_STATUS_INVALID_ARGUMENTS;
            break;
     }

     return status;
}

static void Ma_Db_Browse_Event_Handler(uint32_t event, void *payload)
{
    MA_DB_RESPONSE_HANDLE session_handle = 0;
    MA_DB_BROWSE_SESSION *browse_session = NULL;
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_BROWSE_HANDLER *browse_handler = f_browse_cont_handler;
    MA_DB_BOOL browse_handled = MA_DB_FALSE;
    MA_DB_BROWSE_REQ_PAYLOAD *req_payload = (MA_DB_BROWSE_REQ_PAYLOAD*)payload;
    MA_DB_BROWSE_REQUEST_PARAMS* request = req_payload->request_params;
    MA_DB_RESPONSE* response = req_payload->response_params;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_PARAMS(("Ma_Db_Browse: id [%s] index [%lu] count [%lu]",
                      request->id.data, request->starting_index,
                      request->num_requested_items));

    do
    {
        /* Get the browse session*/
        if(MA_DB_STATUS_OK != Ma_Db_GetFreeBrowseSession(&browse_session, &session_handle))
        {
            MA_DB_LOG_ERROR(("Error in getting browse session.\n"));
            status = MA_DB_STATUS_CONFIG_FAILURE;
            break;
        }

        while(browse_handler->handler != NULL)
        {
            if(strcmp(request->id.data, browse_handler->container_id) == 0)
            {
                if((request->resp_type == MA_DB_RESP_TYPE_CONTAINERS) ||
                   (request->resp_type == MA_DB_RESP_TYPE_BOTH))
                {
                    status = browse_handler->handler(request, browse_session);
                }
                else
                {
                    status = MA_DB_STATUS_OBJECT_NOT_FOUND;
                }
                browse_handled = MA_DB_TRUE;
                break;
            }
            browse_handler++;
        }

        /* If browse is not handled above */
        if(browse_handled == MA_DB_FALSE)
        {
            if(IsBrowseReqParamsValid(request))
            {
                status = BrowseDynamicContainer(request,browse_session);
            }
            else
            {
                status = MA_DB_STATUS_OBJECT_NOT_FOUND;
            }
        }

    }while(0);

    /* Update the status in payload as its a sync post and we check the status later */
    req_payload->ret_status = status;

    if(status == MA_DB_STATUS_OK)
    {
        response->resp_handle = session_handle;
        response->count = browse_session->count;
        response->total_count = browse_session->total_db_count;

        MA_DB_LOG_PARAMS(("MA_DB_Browse: resp_handle [%lu] resp_count [%lu] total_count [%lu] ",
                          response->resp_handle, response->count, response->total_count));

    }
    else
    {
        if(browse_session != NULL)
        {
            Ma_Db_DestroyBrowseSession(session_handle);
        }
    }

    return;
}

static MA_DB_STATUS GetObjectListReqParams(MA_DB_OBJ_LIST_REQUEST_INFO *req_params,
                                           MA_DB_OBJ_LIST_REQ_PARAMS *obj_list_params)
{
    MA_DB_TABLE_TYPE table_type = MA_DB_UNKNOWN_TABLE;
    MA_DB_TABLE_INFO *table_info = NULL;
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    const MA_DB_OBJ_TYPE_MAP obj_type_map[] =
    {
        {MA_DB_CDS_UNDEF, MA_DB_UNKNOWN_TABLE},
        {MA_DB_CDS_CONTAINER, MA_DB_UNKNOWN_TABLE},
        {MA_DB_CDS_AUDIO_ITEM, MA_DB_AUDIO_TABLE},
        {MA_DB_CDS_VIDEO_ITEM, MA_DB_VIDEO_TABLE}
    };

    MA_DB_DECLARE_FN();

    /* Get the table type from object type */
    table_type = obj_type_map[req_params->object_type].table_type;
    if(MA_DB_UNKNOWN_TABLE == table_type)
    {
        MA_DB_LOG_ERROR(("Invalid Object type passed "));
        status = MA_DB_STATUS_INVALID_ARGUMENTS;
    }
    else
    {
        if(table_type == MA_DB_AUDIO_TABLE)
        {
            obj_list_params->db_callback = audio_query_callback;
        }
        else if(table_type == MA_DB_VIDEO_TABLE)
        {
            obj_list_params->db_callback = video_query_callback;
        }
    }

    if(status == MA_DB_STATUS_OK)
    {
        /* Get the table information from table type */
        table_info = GetTableInfoByTableType(table_type);
        if(table_info == NULL)
        {
            MA_DB_LOG_ERROR(("Failed to get the table information "));
            status = MA_DB_STATUS_FAILED;
        }
        else
        {
            obj_list_params->table_info = table_info;
        }
    }

    return status;
}

static MA_DB_STATUS GetObjectListCount(MA_DB_OBJ_LIST_REQUEST_INFO *req_params,
                                       MA_DB_OBJ_LIST_REQ_PARAMS *obj_list_params,
                                       MA_DB_ULONG *count)
{
    static char buff[MA_DB_QUERY_STRING_SIZE] = {0};
    SQL_STREAM_OBJ stream_obj;
    SQL_STREAM_OBJ_STATUS sql_str_status;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    char *query_str = NULL;

    MA_DB_DECLARE_FN();

    memset(buff, 0 , sizeof(buff));

    sql_str_status = SQL_Stream_Obj_Create(buff, sizeof(buff),&stream_obj);
    if(sql_str_status == SQL_STREAM_OBJ_STATUS_OK)
    {
        sql_str_status = SQL_Stream_AppendSelectClause(&stream_obj);
        if(sql_str_status == SQL_STREAM_OBJ_STATUS_OK)
        {
            sql_str_status = SQL_Stream_AppendCountClause(&stream_obj);
            sql_str_status = SQL_Stream_AppendSingleCharacter(&stream_obj, '(');
            sql_str_status = SQL_Stream_AppendSingleCharacter(&stream_obj, '*');
            sql_str_status = SQL_Stream_AppendSingleCharacter(&stream_obj, ')');
        }
    }

    if(sql_str_status == SQL_STREAM_OBJ_STATUS_OK)
    {
        sql_str_status = SQL_Stream_AppendStringKnownLen(&stream_obj, " AS ", 4);
        sql_str_status = SQL_Stream_AppendCountClause(&stream_obj);
        sql_str_status = SQL_Stream_AppendStringKnownLen(&stream_obj, " FROM ", 6);
        sql_str_status = SQL_Stream_AppendStringKnownLen(&stream_obj,
                                obj_list_params->table_info->table_name,
                                strlen(obj_list_params->table_info->table_name));
        sql_str_status = SQL_Stream_AppendWhereClause(&stream_obj);
    }

    if(sql_str_status == SQL_STREAM_OBJ_STATUS_OK)
    {
        status = Ma_Db_AppendPropertyFilterParamsToQuery(
                                        obj_list_params->table_info,
                                        req_params->filter_params,
                                        req_params->num_of_filter_params,
                                        &stream_obj);
        if(status == MA_DB_STATUS_OK)
        {
            query_str = (char *)SQL_Stream_Obj_Get_Buffer(&stream_obj);

            status = Ma_Db_Get_Count(query_str,(int *)count);
        }
    }

    return status;
}

static MA_DB_STATUS PrepareQueryForObjectList(MA_DB_OBJ_LIST_REQUEST_INFO *req_params,
                                              MA_DB_OBJ_LIST_REQ_PARAMS *obj_list_params,
                                              SQL_STREAM_OBJ *stream_obj,
                                              MA_DB_ULONG req_count)
{
    SQL_STREAM_OBJ_STATUS sql_stream_status = SQL_STREAM_OBJ_STATUS_OK;
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    do
    {
        /* Create the SQL query starting by adding SELECT clause */
        sql_stream_status = SQL_Stream_AppendSelectAllClause(stream_obj,
                                                (char *)obj_list_params->table_info->table_name,
                                                true);

        if(sql_stream_status != SQL_STREAM_OBJ_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to Append SELECT clause to sql stream "));
            status = MA_DB_STATUS_FAILED;
            break;
        }

        /* Append the WHERE clause before adding all the filters */
        sql_stream_status = SQL_Stream_AppendWhereClause(stream_obj);
        if(sql_stream_status != SQL_STREAM_OBJ_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to Append WHERE clause to sql stream "));
            status = MA_DB_STATUS_FAILED;
            break;
        }

        status = Ma_Db_AppendPropertyFilterParamsToQuery(
                                        obj_list_params->table_info,
                                        req_params->filter_params,
                                        req_params->num_of_filter_params,
                                        stream_obj);
        if(status != MA_DB_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to Append Filter Params to sql stream "));
            status = MA_DB_STATUS_FAILED;
            break;
        }

        sql_stream_status = SQL_Stream_AppendLimit(stream_obj,req_count);
        if(sql_stream_status != SQL_STREAM_OBJ_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to Append LIMIT clause to sql stream "));
            status = MA_DB_STATUS_FAILED;
            break;
        }

        sql_stream_status = SQL_Stream_AppendOffset(stream_obj,req_params->req_indx);
        if(sql_stream_status != SQL_STREAM_OBJ_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to Append OFFSET clause to sql stream "));
            status = MA_DB_STATUS_FAILED;
            break;
        }

    }while(0);

    return status;
}

static MA_DB_STATUS GetObjectList(MA_DB_OBJ_LIST_REQUEST_INFO *req_params,
                                  MA_DB_OBJ_LIST_REQ_PARAMS *obj_list_params,
                                  MA_DB_BROWSE_SESSION *p_session)
{
    SQL_STREAM_OBJ stream_obj;
    SQL_STREAM_OBJ_STATUS sql_stream_status = SQL_STREAM_OBJ_STATUS_OK;
    static char buff[MA_DB_QUERY_STRING_SIZE] = {0};
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_OBJECT **p_object = NULL;
    char *sql_statement = NULL;
    MA_DB_CALLBACK_INFO callback_info;

    MA_DB_DECLARE_FN();

    memset(buff, 0 , sizeof(buff));
    memset(&callback_info, 0, sizeof(callback_info));

    p_object = AllocateMemForObjectList(obj_list_params->request_count);

    if(NULL != p_object)
    {
        sql_stream_status = SQL_Stream_Obj_Create(buff, sizeof(buff),
                                                   &stream_obj);

        if(sql_stream_status == SQL_STREAM_OBJ_STATUS_OK)
        {
            status = PrepareQueryForObjectList(req_params, obj_list_params,
                                               &stream_obj,
                                               obj_list_params->request_count);

            if(status == MA_DB_STATUS_OK)
            {
                p_session->total_db_count = obj_list_params->total_count;
                p_session->max_count = obj_list_params->request_count;
                p_session->object_list = p_object;

                callback_info.p_results = p_session;

                sql_statement = SQL_Stream_Obj_Get_Buffer(&stream_obj);

                status = Ma_Db_ExecuteQuery(sql_statement,
                                obj_list_params->db_callback,
                                (void *)&callback_info);
            }
        }

        if(status != MA_DB_STATUS_OK)
        {
            FreeObjectList(p_object, obj_list_params->request_count);
        }
    }
    else
    {
        MA_DB_LOG_ERROR(("failed to allocate memory !!!"));
        status = MA_DB_STATUS_FAILED;
    }

    return status;
}

static void Ma_Db_Get_Obj_list_Event_Handler(uint32_t event, void *payload)
{
    MA_DB_GET_OBJECT_LIST_PAYLOAD *req_payload = (MA_DB_GET_OBJECT_LIST_PAYLOAD*)payload;
    MA_DB_OBJ_LIST_REQUEST_INFO *req_info = req_payload->req_info;
    MA_DB_STATUS status = MA_DB_STATUS_INVALID_ARGUMENTS;
    MA_DB_RESPONSE_HANDLE resp_handle = 0;
    MA_DB_BROWSE_SESSION *p_browse_session = NULL;
    MA_DB_OBJ_LIST_REQ_PARAMS obj_list_params;
    MA_DB_ULONG total_db_count = 0;

    MA_DB_DECLARE_FN();

    do
    {
        memset(&obj_list_params, 0 , sizeof(obj_list_params));

        if(!((req_info->object_type == MA_DB_CDS_AUDIO_ITEM) ||
             (req_info->object_type == MA_DB_CDS_VIDEO_ITEM)))
        {
            MA_DB_LOG_PARAMS(("Invalid object type passed "));
            break;
        }

        status = Ma_Db_GetFreeBrowseSession(&p_browse_session, &resp_handle);
        if(status != MA_DB_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("failed to get a free session !!!"));
            break;
        }

        status = GetObjectListReqParams(req_info, &obj_list_params);
        if(status != MA_DB_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("GetObjectListReqParams failed !!"));
            break;
        }

        status = GetObjectListCount(req_info, &obj_list_params, &total_db_count);
        if(status != MA_DB_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to get the object list count "));
            break;
        }

        MA_DB_LOG_INFO(("Total DB count = %lu",total_db_count));

        if(total_db_count)
        {
            obj_list_params.request_count = req_info->request_count;
            obj_list_params.total_count = total_db_count;

            AdjustRequestCount(req_info->req_indx,
                               obj_list_params.total_count,
                               &(obj_list_params.request_count));

            MA_DB_LOG_INFO(("Adjusted request count  = %lu",obj_list_params.request_count));

            if(obj_list_params.request_count > 0)
            {
                status = GetObjectList(req_info,
                                       &obj_list_params, p_browse_session);
            }
            else
            {
                MA_DB_LOG_INFO(("No objects found the requested range req_indx = %lu req_count = %lu",
                                req_info->req_indx, req_info->request_count));
            }
        }
        else
        {
            MA_DB_LOG_INFO(("No objects matching the request !!!"));
        }
    }while(0);

    req_payload->ret_status = status;

    if(status != MA_DB_STATUS_OK)
    {
        if(p_browse_session)
        {
            Ma_Db_DestroyBrowseSession(resp_handle);
        }
    }
    else
    {
         req_info->resp_handle = resp_handle;
    }

    return;
}



static void FreeContainerObject(MA_DB_UPNP_CDS_CONTAINER *cont)
{
    MA_DB_DECLARE_FN();

    DESTROY_SYSTEM_STRING_HANDLE(cont->id);
    DESTROY_SYSTEM_STRING_HANDLE(cont->parent_id);
    DESTROY_SYSTEM_STRING_HANDLE(cont->title);
    DESTROY_SYSTEM_STRING_HANDLE(cont->udn);
    DESTROY_SYSTEM_STRING_HANDLE(cont->upnp_class);

    return;
}

static void FreeAudioItem(MA_DB_UPNP_CDS_AUDIO_ITEM *item)
{
    MA_DB_DECLARE_FN();

    DESTROY_SYSTEM_STRING_HANDLE(item->id);
    DESTROY_SYSTEM_STRING_HANDLE(item->parent_id);
    DESTROY_SYSTEM_STRING_HANDLE(item->src_obj_id);
    DESTROY_SYSTEM_STRING_HANDLE(item->title);
    DESTROY_SYSTEM_STRING_HANDLE(item->upnp_class);
    DESTROY_SYSTEM_STRING_HANDLE(item->res);
    DESTROY_SYSTEM_STRING_HANDLE(item->protocol_info);
    DESTROY_SYSTEM_STRING_HANDLE(item->album_art_uri);
    DESTROY_SYSTEM_STRING_HANDLE(item->genre);
    DESTROY_SYSTEM_STRING_HANDLE(item->description);
    DESTROY_SYSTEM_STRING_HANDLE(item->long_description);
    DESTROY_SYSTEM_STRING_HANDLE(item->rating);
    DESTROY_SYSTEM_STRING_HANDLE(item->udn);

    return;
}

static void FreeVideoItem(MA_DB_UPNP_CDS_VIDEO_ITEM *item)
{
    MA_DB_DECLARE_FN();

    DESTROY_SYSTEM_STRING_HANDLE(item->id);
    DESTROY_SYSTEM_STRING_HANDLE(item->parent_id);
    DESTROY_SYSTEM_STRING_HANDLE(item->src_obj_id);
    DESTROY_SYSTEM_STRING_HANDLE(item->title);
    DESTROY_SYSTEM_STRING_HANDLE(item->upnp_class);
    DESTROY_SYSTEM_STRING_HANDLE(item->res);
    DESTROY_SYSTEM_STRING_HANDLE(item->protocol_info);
    DESTROY_SYSTEM_STRING_HANDLE(item->album_art_uri);
    DESTROY_SYSTEM_STRING_HANDLE(item->genre);
    DESTROY_SYSTEM_STRING_HANDLE(item->description);
    DESTROY_SYSTEM_STRING_HANDLE(item->long_description);
    DESTROY_SYSTEM_STRING_HANDLE(item->rating);
    DESTROY_SYSTEM_STRING_HANDLE(item->udn);
    DESTROY_SYSTEM_STRING_HANDLE(item->actor);
    DESTROY_SYSTEM_STRING_HANDLE(item->director);
    DESTROY_SYSTEM_STRING_HANDLE(item->friendly_name);
    DESTROY_SYSTEM_STRING_HANDLE(item->event_ref);

    return;
}

static MA_DB_STATUS RetreiveDynamicObjMetadata(MA_DB_BROWSE_METADATA_REQ_PAYLOAD *req_payload,
                                               MA_DB_BROWSE_SESSION *browse_session)
{
    char id[MA_DB_MAX_LEN_STRING_DATA] = {0};
    char* tokens[MA_DB_MAX_NUM_TOKENS] = {NULL};
    char delims[] = "/";
    MA_DB_CALLBACK_INFO container_callback_info;
    DBENGINE_API_Callback callback_fn = NULL;
    char column_id[MA_DB_MAX_STR_LEN]  = {0};
    MA_DB_VIEW_TYPE view_type = MA_DB_VIEW_TYPE_INVALID;
    UBYTE level = 0;
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    /* Initialize the callback related info */
    memset (&container_callback_info, 0, sizeof(MA_DB_CALLBACK_INFO));

    /* Find the number of tokens */
    strncpy(id, req_payload->object_id, MA_DB_MAX_LEN_STRING_DATA-1);
    id[MA_DB_MAX_LEN_STRING_DATA-1] = '\0';
    tokens[0] = strtok(id, delims);
    while (tokens[level] != NULL)
    {
        tokens[++level] = strtok(NULL, delims);
    }

    switch(level)
    {
        case MA_DB_CONTAINER_LEVEL_DYNAMIC_TOP: /* /hn/audio/genre/genre1 OR /hn/video/genre/genre1 */
        {
            callback_fn = container_query_callback;

            if(strstr(req_payload->object_id,MA_DB_CONTAINER_ID_AUDIO_GENRE) != NULL)
            {
              view_type = MA_DB_AUDIO_GENRE;
              strncpy(container_callback_info.parent_ID,
                      MA_DB_CONTAINER_ID_AUDIO_GENRE, MA_DB_MAX_STR_LEN);
            }
            else if(strstr(req_payload->object_id,MA_DB_CONTAINER_ID_AUDIO_TITLE) != NULL)
            {
              view_type = MA_DB_AUDIO_TITLE;
              strncpy(container_callback_info.parent_ID,
                      MA_DB_CONTAINER_ID_AUDIO_TITLE, MA_DB_MAX_STR_LEN);
            }
            else if(strstr(req_payload->object_id,MA_DB_CONTAINER_ID_VIDEO_GENRE) != NULL)
            {
              view_type = MA_DB_VIDEO_GENRE;
              strncpy(container_callback_info.parent_ID,
                      MA_DB_CONTAINER_ID_VIDEO_GENRE, MA_DB_MAX_STR_LEN);
            }
            else if(strstr(req_payload->object_id,MA_DB_CONTAINER_ID_VIDEO_TITLE) != NULL)
            {
                view_type = MA_DB_VIDEO_TITLE;
                strncpy(container_callback_info.parent_ID,
                        MA_DB_CONTAINER_ID_VIDEO_TITLE, MA_DB_MAX_STR_LEN);
            }
            else
            {
                MA_DB_LOG_ERROR(("Unknown token at level 4. value: %s\n", tokens[3]));
                status = MA_DB_STATUS_INVALID_ARGUMENTS;
            }

            if(MA_DB_VIEW_TYPE_INVALID != view_type)
            {
                container_callback_info.column_type = view_type;
                container_callback_info.p_results = browse_session;

                status = RetreiveObjectMetadata(browse_session,
                                    tokens[level-1], view_type, callback_fn,
                                    &container_callback_info);
            }
         }
         break;

         case MA_DB_CONTAINER_LEVEL_DYNAMIC_SUB:
         {
            if(strstr(req_payload->object_id,MA_DB_CONTAINER_ID_AUDIO) != NULL)
            {
                callback_fn = audio_query_callback;
                view_type = MA_DB_AUDIO_ROW_ID;
            }
            else if(strstr(req_payload->object_id,MA_DB_CONTAINER_ID_VIDEO) != NULL)
            {
                callback_fn = video_query_callback;
                view_type = MA_DB_VIDEO_ROW_ID;
            }
            else
            {
                MA_DB_LOG_ERROR(("Unknown token at level 5. value: %s\n", tokens[4]));
                status = MA_DB_STATUS_INVALID_ARGUMENTS;
            }

            if(MA_DB_VIEW_TYPE_INVALID != view_type)
            {
                /* Initialize the container callback related info */
                memset (&container_callback_info, 0, sizeof(MA_DB_CALLBACK_INFO));
                container_callback_info.column_type = view_type;
                container_callback_info.p_results = browse_session;

                decode_object_id(req_payload->object_id, column_id, sizeof(column_id),
                                (char *)container_callback_info.parent_ID,
                                sizeof(container_callback_info.parent_ID));

                status = RetreiveObjectMetadata(browse_session,
                                    column_id, view_type, callback_fn,
                                    &container_callback_info);

            }
        }
        break;


       default:
           status = MA_DB_STATUS_OBJECT_NOT_FOUND;
           break;
    }

    return status;
}

static void Ma_Db_Retreive_Metadata_Ev_Handler(uint32_t event, void *payload)
{
    MA_DB_BROWSE_METADATA_REQ_PAYLOAD *req_payload =
                                 (MA_DB_BROWSE_METADATA_REQ_PAYLOAD *)payload;
    MA_DB_RESPONSE_HANDLE session_handle = 0;
    MA_DB_BROWSE_SESSION *browse_session = NULL;
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_BROWSE_METADATA_HANDLER *handler_list = f_browse_metadata_handler;
    MA_DB_BOOL browse_handled = MA_DB_FALSE;

    MA_DB_DECLARE_FN();

    do
    {
        /* Get the browse session*/
        if(MA_DB_STATUS_OK != Ma_Db_GetFreeBrowseSession(&browse_session, &session_handle))
        {
            MA_DB_LOG_ERROR(("Error in getting browse session."));
            status = MA_DB_STATUS_FAILED;
            break;
        }

        while(handler_list->container_id != NULL)
        {
            if(strcmp(handler_list->container_id, req_payload->object_id) == 0)
            {
                status = handler_list->handler(req_payload->object_id,browse_session);
                browse_handled = MA_DB_TRUE;
                break;
            }
            handler_list++;
        }

        if(browse_handled == MA_DB_FALSE)
        {
            status = RetreiveDynamicObjMetadata(req_payload,browse_session);
        }
    }while(0);

    /* Update the status in payload as its a sync post and we check the status later */
    req_payload->ret_status = status;

    if(status == MA_DB_STATUS_OK)
    {
        *(req_payload->resp_handle) = session_handle;
    }
    else
    {
        if(NULL != browse_session)
        {
            Ma_Db_DestroyBrowseSession(session_handle);
        }
    }
    return;
}

static void FreeObjectData(MA_DB_OBJECT *object)
{
    if(object!= NULL)
    {
        switch(object->type)
        {
            case MA_DB_CDS_CONTAINER:
                FreeContainerObject(&(object->data.cont));
                break;

            case MA_DB_CDS_AUDIO_ITEM:
                FreeAudioItem(&(object->data.audio_item));
                break;

            case MA_DB_CDS_VIDEO_ITEM:
                FreeVideoItem(&(object->data.video_item));
                break;

            default:
                break;

        }
    }
}

static MA_DB_BOOL IsBrowseReqParamsValid(MA_DB_BROWSE_REQUEST_PARAMS* request)
{
    char id[MA_DB_MAX_LEN_STRING_DATA];
    char* tokens[MA_DB_MAX_NUM_TOKENS];
    char delims[] = "/";
    int level = 0;
    MA_DB_BOOL ret_status = MA_DB_TRUE;

    MA_DB_DECLARE_FN();

    strncpy(id, request->id.data, MA_DB_MAX_LEN_STRING_DATA-1);
    id[MA_DB_MAX_LEN_STRING_DATA-1] = '\0';
    tokens[0] = strtok(id, delims);
    while (tokens[level] != NULL)
    {
        tokens[++level] = strtok(NULL, delims);
    }

    MA_DB_LOG_INFO(("Token Level = %d request->resp_type = %u ",level,request->resp_type));

    if((level < MA_DB_CONTAINER_LEVEL_DYNAMIC_TOP) &&
       (request->resp_type == MA_DB_RESP_TYPE_ITEMS))
    {
        MA_DB_LOG_INFO(("No items at level %d so notify the same  ",level));
        ret_status = MA_DB_FALSE;
    }
    else if((level == MA_DB_CONTAINER_LEVEL_DYNAMIC_TOP) &&
        (request->resp_type == MA_DB_RESP_TYPE_CONTAINERS))
    {
        MA_DB_LOG_INFO(("No containers at level %u so notify the same  ",level));
        ret_status = MA_DB_FALSE;
    }
    else
    {

    }

    return ret_status;
}

