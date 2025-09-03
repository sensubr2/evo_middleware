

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
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           :  navigator_test.c
 *  Author                :   Chandrashekar D kadlajji
 *  Originated          :
 *
 *  Description         : This contains the Discovery manager implementations of the Navigator module.
 *
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
     /* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
     
     /*General  Include */
#include "ucos.h"
     
     /*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"
     
     /*Intermodule Include*/
#include "upnp.h"
#include "ixml.h"
#include "upnptools.h"
     
     /*Intramodule Include*/
#include "navitypes.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_upnp.h"
     
#include "navigator_utils.h"
#include "navigator_item_mgr.h"
#include "navigator_container_mgr.h"
#include "navigator_browse_mgr.h"

NAV_API_STATUS Test_DiscoveryCallback(NAV_OPERATION_HANDLE discovery_session_handle,
        NAV_ULONG device_number,
        NAV_DEVICE_NOTIFY_TYPE ntfy_type,
        NAV_API_TYPE api_type,
        NAV_USHORT upnp_error_code);

NAV_API_STATUS Test_get_sessioncb(NAV_SESSION_TYPE session_type,
        NAV_OPERATION_HANDLE  session_handle,
        NAV_SESSION_PROPERTY *properties,
        NAV_USHORT num_properties_requested,
        NAV_USER_COOKIE user_ctx);

static NAV_API_STATUS Test_startDevDisc();

extern NAV_INT32 NAV_SOAP_SetParamUpnpCallBack( Upnp_EventType event_type,
                                                       void* event, void* cookie );

NAV_OPERATION_HANDLE        g_session_handle;
PARAMBAG_PARAMETER_BAG      g_param_bag   =   PARAMBAG_INVALID_HANDLE;



#if 0
void Navigator_test()
{

    NAV_USHORT choice;
    NAV_ULONG status;

    /*Pre condition Navigator is already initialised, i.e NAVIGATOR_ComponentInit is already invoked*/

    printf (" \n************* TEST APP of NAVIGATOR ************* \n\n");


    printf (" \n Please enter the choice routine to be tested \n\n");

    printf (" \n  1  ----->>>>   To start the device discovery \n\n\n");

    printf (" \n  2  ----->>>>   To get the session properties  \n\n\n");

    printf (" \n  3  ----->>>>   To stop the device discovery  \n\n\n");

    printf (" \n  Inside the case start the device discovery ..........  \n\n\n");
    status = Test_startDevDisc();
    printf (" \n  return status of start discovery is ox%x..........  \n\n\n",status);


    printf("\n enter your choice\n");
    scanf("%d",&choice);

    switch(choice)
    {
        case 1:


            break;

        case 2:

            printf (" \n  Test code not yet added ..........  \n\n\n");
            break;

        case 3:

            printf (" \n  Test code not yet added ..........  \n\n\n");
            break;

        default:

            printf (" \n  junk input  ..........  \n\n\n");
            break;

    }


}


static NAV_API_STATUS Test_startDevDisc()
{

    NAV_OPERATION_HANDLE  discovery_handle;
    PARAMBAG_PARAMETER_BAG param_bag;
    NAV_API_STATUS status;
    PARAMBAG_BAG_PARAMETER param_devtype;
    PARAMBAG_BAG_PARAMETER param_serchtarget;
    PARAMBAG_BAG_PARAMETER param_timeout;



    printf("\n Inside the function Test_startDevDisc");

    do
    {
        /*Create the parambag for search target*/

        status =  PARAMBAG_API_Create(&param_bag);
        if ( status != NAV_STATUS_OK)
        {
            printf("\n PARAMBAG_API_ParameterBagCreate failed with status 0X%X",status);
            break;
        }

        printf("\n PARAMBAG_API_ParameterBagCreated and the parambag id is 0X%X",param_bag);

        /*set the parameters*/

        /*add the device type*/
        param_devtype.type = NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        param_devtype.data_type = PARAMBAG_PARAM_DATATYPE_INT;
        param_devtype.data.int_value = DLNA_DMS;

        status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, 1);
        if ( status != NAV_STATUS_OK)
        {
            printf("\n PARAMBAG_API_SetParameter failed with status 0X%X",status);
            break;
        }

        /*add the search target*/
        param_serchtarget.type = NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
        param_serchtarget.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
        param_serchtarget.data.string_data.string = "urn:schemas-upnp-org:device:MediaServer:1";
        param_serchtarget.data.string_data.string_len = 40;
        status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, 1);
        if ( status != NAV_STATUS_OK)
        {
            printf("\n PARAMBAG_API_SetParameter failed with status 0X%X",status);
            break;
        }

        /*add the timeout value*/
        param_timeout.type = NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        param_timeout.data_type = PARAMBAG_PARAM_DATATYPE_INT;
        param_timeout.data.int_value = 5;
        status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, 1);
        if ( status != NAV_STATUS_OK)
        {
            printf("\n PARAMBAG_API_SetParameter failed with status 0X%X",status);
            break;
        }

        /*Call the discovery API*/
        status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle ,param_bag, Test_DiscoveryCallback);
        if ( status == NAV_STATUS_NOT_OK)
        {
            printf("\n NAVIGATOR_API_DeviceDiscoveryStart  failed with status 0X%X",status);
            break;
        }

        printf("\n Success and Discovery session id assigned is 0X%X",discovery_handle);

    }while(NAV_FALSE);

    return status;


}


NAV_API_STATUS Test_DiscoveryCallback(NAV_OPERATION_HANDLE discovery_session_handle,
        NAV_ULONG device_number,
        NAV_DEVICE_NOTIFY_TYPE ntfy_type,
        NAV_API_TYPE api_type,
        NAV_USHORT upnp_error_code)
{
    NAV_SESSION_PROPERTY   properties;
    NAV_APPLICATION_ALLOCATED_MEMORY application_memory;
    NAV_API_STATUS status;
    NAV_DEVICE_INFO_REQUEST device_info_request;


    printf("\n Inside Test_DiscoveryCallback  the device with device number %d. to session id 0X%X.. ",device_number,discovery_session_handle);

    if( ntfy_type == NAV_DEV_ADDED_COMPATIBLE )
    {

        (device_info_request.application_mem).allocated_memory = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        (device_info_request.application_mem).allocate_size = (sizeof(NAV_PARTIAL_DEVICE_INFO));

        printf("\n Chandru Application memory allocated is at %p... ",application_memory.allocated_memory);


        device_info_request.device_number = device_number;
        device_info_request.type_of_request = NAV_DEVICE_INFO_PARTIAL;


        properties.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        properties.type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
        ((properties.data).aggr_data).data    = &device_info_request;
        ((properties.data).aggr_data).data_len = sizeof(device_info_request) +sizeof(NAV_PARTIAL_DEVICE_INFO);

        status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_DISCOVERY_SESSION, discovery_session_handle, &properties, 1, Test_get_sessioncb);

        printf("\n NAVIGATOR_API_GetSessionProperties return status  is %d... ",status);
    }
    else if ( ntfy_type == NAV_DEV_REMOVED )
    {
        printf("\n Inside Test_DiscoveryCallback  the device with device number %d.is removed",device_number);
    }
#if 0
    else if ( ntfy_type == NAV_DEV_DISCOVRY_TIMEOUT )
    {
        printf("\n Inside Test_DiscoveryCallback  tdiscovery timedout \n");
    }
#endif
}

NAV_API_STATUS Test_get_sessioncb(NAV_SESSION_TYPE session_type,
        NAV_OPERATION_HANDLE  session_handle,
        NAV_SESSION_PROPERTY *properties,
        NAV_USHORT num_properties_requested)
{

    NAV_DEVICE_INFO_REQUEST *dev_info;

    static NAV_USHORT count;

    printf("\n Test_get_sessioncb  is called !! ... \n");

    dev_info = (NAV_DEVICE_INFO_REQUEST *)(properties->data.aggr_data.data);

    printf("\n Test_get_sessioncb Name of the server %s and dev number = %d\n",((NAV_PARTIAL_DEVICE_INFO *)((dev_info->application_mem).allocated_memory))->friendly_name,((NAV_PARTIAL_DEVICE_INFO *)((dev_info->application_mem).allocated_memory))->device_number);

    NAV_PORT_free((dev_info->application_mem).allocated_memory);
    count++;

    if (count ==4)
    {
        printf("\n Chadnru 3 devices discovered and stopping the UPNP search ... \n");
        NAVIGATOR_API_DeviceDiscoveryStop(session_handle);
        count =0;
    }


}



void TestNavigatorBrowseFunctionality(void);

/*******************************************************************************/
/******************************* BROWSER API ***********************************/
static int count;

PARAMBAG_BAG_PARAMETER pb_parameter_arr_set[4];
PARAMBAG_PARAMETER_BAG param_bag;


void disp_upnp_cds_object(NAV_UPNP_CDS_OBJECT * p_cds_object)
{
    printf("\r\nID : %s\r\nParent ID : %s\r\nGrand Parent ID : %s \r\nTitle : %s\r\nWrite Status : %s\r\nIcon : %s \r\nRestricted : %d\r\nObject Creator:%s\r\n ",
            p_cds_object->id, p_cds_object->parent_id, p_cds_object->grand_parent_id,
            p_cds_object->title, p_cds_object->write_status, p_cds_object->icon,
            p_cds_object->restricted, p_cds_object->creator);
    /* Update Object ID for multilevel browse */
    //test_update_object_id(p_cds_object->id);
}

void disp_upnp_cds_item(NAV_UPNP_CDS_ITEM * p_upnp_cds_item)
{
    printf("\r\nres:%s\r\nRef ID:%s\n", p_upnp_cds_item->res, p_upnp_cds_item->ref_id);

}

void disp_upnp_cds_audio_item(NAV_UPNP_CDS_AUDIO_ITEM * p_upnp_cds_audio_item)
{
    printf("\r\nObject Type: CDS_AUDIO_ITEM\r\nBit Rate : %ld\r\nDuration : %ld\r\nDescription : %s\r\nGenre : %s\r\nlanguage : %s\r\nlong description:%s\r\npublisher : %s\r\nRelation : %s\r\nRights : %s\r\n",
            p_upnp_cds_audio_item->bitrate,
            p_upnp_cds_audio_item->duration,
            p_upnp_cds_audio_item->description,
            p_upnp_cds_audio_item->genre,
            p_upnp_cds_audio_item->language,
            p_upnp_cds_audio_item->long_description,
            p_upnp_cds_audio_item->publisher,
            p_upnp_cds_audio_item->relation,
            p_upnp_cds_audio_item->rights
          );
}

void disp_upnp_cds_image_item(NAV_UPNP_CDS_IMAGE_ITEM * p_upnp_cds_image_item)
{
    printf("Long Description:%s\r\nStorage Medium:%s\r\nDescription:%s\r\nPublisher:%s\r\nDate:%s\r\nRights:%s\r\nRating:%d\r\nSize:%ld\r\n",
            p_upnp_cds_image_item->long_description,
            p_upnp_cds_image_item->storage_medium,
            p_upnp_cds_image_item->description,
            p_upnp_cds_image_item->publisher,
            p_upnp_cds_image_item->date,
            p_upnp_cds_image_item->rights,
            p_upnp_cds_image_item->rating,
            p_upnp_cds_image_item->size
          );
}

void disp_nav_resp_object(NAV_OBJECT * p_nav_object)
{
    printf("\r\nDisplaying Response Objects");
    switch(p_nav_object->type)
    {
        case CDS_CONTAINER:
            printf("Object Type: CDS_CONTAINER\r\nChild Count:%d\r\nCreate Class:%s\r\nSearch Class:%s\r\n",
                    p_nav_object->generic_object.container.child_count,
                    p_nav_object->generic_object.container.create_class,
                    p_nav_object->generic_object.container.search_class);

            disp_upnp_cds_object(& (p_nav_object->generic_object.container.object) );
            break;

        case CDS_STORAGE_FOLDER:
            printf("Object Type: CDS_STORAGE_FOLDER\r\nstorage_used:%s\r\nChild Count:%d\r\nCreate Class:%s\r\nSearch Class:%s\r\nSearchable:%d\r\nRestricted:%d ",
                    p_nav_object->generic_object.storage_folder.storage_used,
                    p_nav_object->generic_object.storage_folder.container.child_count,
                    p_nav_object->generic_object.storage_folder.container.create_class,
                    p_nav_object->generic_object.storage_folder.container.search_class,
                    p_nav_object->generic_object.storage_folder.container.searchable,
                    p_nav_object->generic_object.storage_folder.container.restricted
                  );
            disp_upnp_cds_object(& (p_nav_object->generic_object.storage_folder.container.object) );
            break;

        case CDS_ITEM:
            printf("\r\nObject Type: CDS_ITEM");
            disp_upnp_cds_item(& (p_nav_object->generic_object.item) );
            disp_upnp_cds_object(& (p_nav_object->generic_object.item.object) );
            break;

        case CDS_AUDIO_ITEM:
            printf("\r\nObject Type: CDS_AUDIO_ITEM\r\n");
            disp_upnp_cds_audio_item( & (p_nav_object->generic_object.audio_item) );

            disp_upnp_cds_item(& (p_nav_object->generic_object.audio_item.item) );

            disp_upnp_cds_object(& (p_nav_object->generic_object.audio_item.item.object) );
            break;

        case CDS_MUSIC_TRACK:
            printf("\r\nObject Type: CDS_MUSIC_TRACK\r\nAlbum: %s\r\nArtist: %s\r\nContributor: %s\r\nDate: %s\r\nOrg TrackNumber: %s\r\nPlaylist: %s\r\nStorage Medium: %s\r\n",
                    p_nav_object->generic_object.music_track.album,
                    p_nav_object->generic_object.music_track.artist,
                    p_nav_object->generic_object.music_track.contributor,
                    p_nav_object->generic_object.music_track.date,
                    p_nav_object->generic_object.music_track.original_track_number,
                    p_nav_object->generic_object.music_track.playlist,
                    p_nav_object->generic_object.music_track.storage_medium
                  );
            disp_upnp_cds_audio_item(& (p_nav_object->generic_object.music_track.audio_item) );

            disp_upnp_cds_item ( (NAV_UPNP_CDS_ITEM *)(&(p_nav_object->generic_object.music_track.audio_item.item)) );

            disp_upnp_cds_object( (NAV_UPNP_CDS_OBJECT *) (&(p_nav_object->generic_object.music_track.audio_item.item.object)) );

            break;

        case CDS_VIDEO_ITEM:
            printf("\r\nObject Type: CDS_VIDEO_ITEM\r\nActor:%s\r\nGenre:%s\r\nLong Desc:%s\r\nProducer:%s\r\nDirector:%s\r\nDescription:%s\r\nPublisher:%s\r\nLanguage:%s\r\nRelation:%s\r\nDuration:%ld\r\nBitRate:%ld\r\nRating:%d\r\n",
                    p_nav_object->generic_object.video_item.actor,
                    p_nav_object->generic_object.video_item.genre,
                    p_nav_object->generic_object.video_item.long_description,
                    p_nav_object->generic_object.video_item.producer,
                    p_nav_object->generic_object.video_item.director,
                    p_nav_object->generic_object.video_item.description,
                    p_nav_object->generic_object.video_item.publisher,
                    p_nav_object->generic_object.video_item.language,
                    p_nav_object->generic_object.video_item.relation,
                    p_nav_object->generic_object.video_item.duration,
                    p_nav_object->generic_object.video_item.bitrate,
                    p_nav_object->generic_object.video_item.rating );

            disp_upnp_cds_item ( (NAV_UPNP_CDS_ITEM *)(&(p_nav_object->generic_object.video_item.item)) );

            disp_upnp_cds_object( (NAV_UPNP_CDS_OBJECT *) (&(p_nav_object->generic_object.video_item.item.object)) );

            break;


        case CDS_PHOTO:
            printf("\r\nObject Type:CDS_PHOTO:\r\nAlbum :%s\r\n",
                    p_nav_object->generic_object.photo.album);

            disp_upnp_cds_image_item((NAV_UPNP_CDS_IMAGE_ITEM *) (&(p_nav_object->generic_object.photo.image_item)));

            disp_upnp_cds_item ( (NAV_UPNP_CDS_ITEM *)(&(p_nav_object->generic_object.photo.image_item.item)) );

            disp_upnp_cds_object( (NAV_UPNP_CDS_OBJECT *) (&(p_nav_object->generic_object.photo.image_item.item.object)) );

            break;

        default :
            printf("\r\n APPLICATION: Default Case: Object Type: %d", p_nav_object->type);

    }
}

NAV_API_STATUS NavigatorBrowserCallBack(NAV_OPERATION_HANDLE  browse_session_handle,
        void *browse_response,
        NAV_BROWSE_NOTIFY_TYPE ntfy_type,
        NAV_API_TYPE api_type,
        NAV_USHORT upnp_error_code,
        NAV_USER_COOKIE user_ctx)
{
    int status, i = 0;
    NAV_BROWSE_RESPONSE * p_browse_resp = NULL;

    printf("\r\nAPPLICATION: Inside Browser Response Callback function: NavigatorBrowserCallBack() [SessionID:%x - Status:%d - Error Code:%d]\r\n",
            browse_session_handle, ntfy_type, upnp_error_code);

    p_browse_resp = (NAV_BROWSE_RESPONSE *) browse_response;

    do
    {
        if(NULL == p_browse_resp)
        {
            printf("\r\nAPPLICATION: Browse response structure is NULL");
            break;
        }

        printf("\r\nAPPLICATION: Browse Operation Response: [Error Code:%d - Status:%d - UserCtx:%d]\n",
                upnp_error_code, ntfy_type, user_ctx);
        printf("\r\nAPPLICATION: Total Number of Objects in Browse Response:%d\nNumber of Objects Returned:%d\n",
                p_browse_resp->total_count, p_browse_resp->number_returned);

        if(NULL == p_browse_resp->p_dlna_object)
        {
            printf("\r\nAPPLICATION: Browse Operation Failed........");
            break;
        }

        /* Display Respone parameters */
        for(i = 0; i < p_browse_resp->number_returned; i++)
        {
            //     printf("\r\nObject Type: %d", ((NAV_OBJECT *)(&(p_browse_resp->p_dlna_object[i])))->type);
            disp_nav_resp_object( ((NAV_OBJECT *)(&(p_browse_resp->p_dlna_object[i]))) );
        }

        switch(count)
        {
            case 0:
                Browse_RootContainer_SubContainers(browse_session_handle);    /* First Level Container Access */
                count ++;
                break;

            case 1:
                Browse_NthContainer_MetaData(browse_session_handle);
                count++;
                break;

            case 2:
                Browse_NthContainer_AudioItemList(browse_session_handle);
                count++;
                break;

            case 3:
                Browse_NthContainer_VideoItemList(browse_session_handle);
                count++;
                break;

            case 4:
                Browse_NthContainer_ImageItemList(browse_session_handle);
                count++;
                break;

            case 5:
                Browse_AudioItem_MetaData(browse_session_handle);
                count++;
                break;

            case 6:
                Browse_VideoItem_MetaData(browse_session_handle);
                count++;
                break;

            case 7:
                Browse_ImageItem_MetaData(browse_session_handle);
                count++;
                break;

            case 8:
                Browse_AnyItems_SubContainer(browse_session_handle);
                count++;
                break;

            case 9:
                Browse_EmptyContainer_ItemList(browse_session_handle);
                count++;
                break;

            case 10:
                Browse_StorageContainer_ItemList(browse_session_handle);
                count++;
                break;

            default:
                printf("\r\nReached Default Case: %d", count);
        }

    } while (0);



    return 0;
}

void disp_line_seperator(char * pstr)
{
    printf("\r\n********************************* %s *********************************\r\n", pstr);
}

void Browse_RootContainer_MetaData(NAV_OPERATION_HANDLE  session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_RootContainer_MetaData");

//    p_browse_request.object_id = "0";
    p_browse_request.object_id = NULL;

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}

void Browse_RootContainer_SubContainers(NAV_OPERATION_HANDLE  session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_RootContainer_SubContainers");

    p_browse_request.object_id = "0";

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}

void Browse_NthContainer_MetaData(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_MetaData");

    p_browse_request.object_id = "0/2/23/29";

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}

void Browse_NthContainer_AudioItemList(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_AudioItemList");

    p_browse_request.object_id = "0/1/7/15/51";

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}


void Browse_NthContainer_VideoItemList(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_VideoItemList");

    p_browse_request.object_id = "0/3/32/38";

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}

void Browse_AudioItem_MetaData(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_AudioItem_MetaData");

    p_browse_request.object_id = "0/1/7/13/68";

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}


void Browse_NthContainer_ImageItemList(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_ImageItemList");

    p_browse_request.object_id = "0/2/23/29";

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}

void Browse_VideoItem_MetaData(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_VideoItem_MetaData");

    p_browse_request.object_id = "0/3/32/38/243";

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}


void Browse_ImageItem_MetaData(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_ImageItem_MetaData");

    p_browse_request.object_id = "0/2/23/29/136";

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}


void Browse_AnyItems_SubContainer(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_AnyItems_SubContainer");

    p_browse_request.object_id = "0/2/23/29/136";

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}

void Browse_EmptyContainer_ItemList(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_EmptyContainer_ItemList");

    p_browse_request.object_id = "0/3/33";

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}

void Browse_StorageContainer_ItemList(NAV_OPERATION_HANDLE session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_StorageContainer_ItemList");

    p_browse_request.object_id = "0/43/85";

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy(p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        printf("APPLICATION: Before BROWSE Operation: session_handle: 0x%X\r\n", session_handle);
        printf("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%d",
                p_browse_request.object_id, p_browse_request.requested_count,
                p_browse_request.starting_index,
                p_browse_request.browse_flag, p_browse_request.application_mem,
                p_browse_request.application_mem.allocate_size);

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 1);
        if(NAV_STATUS_ASYNC != status)
        {
            printf("\r\nAPPLICATION: Failed to Browse the discovered session...:%d\r\n", status);
        }
        else
        {
            printf("\r\nAPPLICATION: Successfully initated Navigator browse request...\r\n");
        }
    }
    else
    {
        printf("\r\nBrowser: Failed to allocate dynamic memory for Browsing...");
    }
}


void TestNavigatorBrowseFunctionality(void)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_BrowseCallBackFn BrCallBackFunc = NULL;     /* Browse Response Callback function */

    NAV_PARAM_SORT_CRITERIA * p_pbag_sort_criteria = NULL;

    NAV_OPERATION_HANDLE  session_handle;   /* Browse Sesssion Handle */

    printf("\r\nBrowser: TestNavigatorBrowseFunctionality() - Entry\r\n");

    /* Initializations */
    BrCallBackFunc = NavigatorBrowserCallBack; /* Assign Browse response callback function */

    /****************************** BROWSER HANDLING ***************************/
    do
    {
        /************************** PARAMBAG Settings ***********************/
        disp_line_seperator("ParamBag Initialization");

        /*Create the parambag for search target*/
        status = PARAMBAG_API_Create(&param_bag);
        if ( status != NAV_STATUS_OK )
        {
            printf("Browser: PARAMBAG_API_Create() failed with status %d\r\n", status);
            break;
        }
        else
        {
            printf("Browser: Successfully created PARAMBAG for BROWSER component <PBag id:0x%x>\r\n", param_bag);
        }


        /* Fill the Param Bag parameters */

        /* Update Control URL */
        pb_parameter_arr_set[0].type = NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type = PARAMBAG_PARAM_DATATYPE_STRING ;
        //      pb_parameter_arr_set[0].data.string_data.string = "http://10.201.76.29:42200/upnp/control/content_directory";
        //      pb_parameter_arr_set[0].data.string_data.string_len = strlen("http://10.201.76.29:42200/upnp/control/content_directory");
        pb_parameter_arr_set[0].data.string_data.string = "http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len = strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        if ( status != NAV_STATUS_OK)
        {
            printf("\r\nBrowser: PARAMBAG_API_SetParameter(NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL) failed with status 0X%X", status);
            break;
        }
        else
        {
            printf("\r\nBrowser: Successfully SET control-url in PARAMBAG");
        }

        /* Update Sort-Criteria  */
        pb_parameter_arr_set[1].type = NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        p_pbag_sort_criteria = NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        p_pbag_sort_criteria->sort_order = NAV_SORT_ASCENDING;
        p_pbag_sort_criteria->type_of_sort = NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data = (void *) p_pbag_sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        if ( status != NAV_STATUS_OK )
        {
            printf("\r\nBrowser: PARAMBAG_API_SetParameter(NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA) failed with status 0X%X", status);
            break;
        }
        else
        {
            printf("\r\nBrowser: Successfully SET sort criteria in PARAMBAG");
        }


        /* Update the Accept-Language */
        pb_parameter_arr_set[2].type = NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type = PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string = "en";
        pb_parameter_arr_set[2].data.string_data.string_len = strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        if ( status != NAV_STATUS_OK)
        {
            printf("\r\nBrowser: PARAMBAG_API_SetParameter(NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE) failed with status 0X%X", status);
            break;
        }
        else
        {
            printf("\r\nBrowser: Successfully SET accept-language in PARAMBAG");
        }


        /* Update DLNA Home n/w navigator type */
        pb_parameter_arr_set[3].type = NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type = PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value = DLNA_DMC;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        if ( status != NAV_STATUS_OK)
        {
            printf("\r\nBrowser: PARAMBAG_API_SetParameter(NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE) failed with status 0X%X",status);
            break;
        }
        else
        {
            printf("\r\nBrowser: Successfully SET navigator-type in PARAMBAG");
        }

        disp_line_seperator("END");
#if 1

        /**********************BROWSER SESSION API's*************************/

        /**********************BROWSER Create / Destroy SESSION API's*************************/
        /* Create a browser session */
        disp_line_seperator("Create / Destroy Browse Sesssion Test");

        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        if(NAV_STATUS_OK != status)
        {
            printf("\r\nBrowser: Failed to create Browser session...:%d\r\n", status);
            break;
        }
        else
        {
            printf("\r\nBrowser: Successfully created a Browser session...[%ld]\r\n", session_handle);
        }

        /* Destroy the Browser session */
        status = NAVIGATOR_API_BrowseDestroySession (session_handle);
        if(NAV_STATUS_OK == status)
        {
            printf("\r\nBrowser: Browser Destroy session is successful...");
        }
        else
        {
            printf("\r\nBrowser: Browser Destroy session is failed... :%d", status);
        }

        disp_line_seperator(" END ");

        /**********************BROWSER Browse Operations API's*************************/
        /* Create a browser session */
        disp_line_seperator(" Navigator Browse Operations Test ");

        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        if(NAV_STATUS_OK != status)
        {
            printf("\r\nBrowser: Failed to create Browser session...\r\n");
            break;
        }
        else
        {
            printf("\r\nBrowser: Successfully created a Browser session...\r\n");
        }

        Browse_RootContainer_MetaData(session_handle); /* First Browse request */
#endif
    }while(NAV_FALSE);

    return status;
}
#endif
#define CORE_DROID_NAV_BROWSE_CONTROL_URL       "http://10.201.76.210:42200/upnp/control/content_directory"

/* Global variable to retrieve the browse notify type from callback function */
static NAV_BROWSE_NOTIFY_TYPE   f_browsing_notify_type;


/*"http://10.201.76.203:42200/upnp/control/content_directory" /* Media-server URL */

NAV_API_STATUS CORE_DROID_BrowsingCallBack( NAV_OPERATION_HANDLE      browse_session_handle,
                                      void                      *browse_response,
                                      NAV_BROWSE_NOTIFY_TYPE    ntfy_type,
                                      NAV_API_TYPE              api_type,
                                      NAV_INT32                 upnp_error_code,
                                      NAV_USER_COOKIE           user_ctx );


NAV_API_STATUS Test_get_sessioncb(NAV_SESSION_TYPE session_type,
        NAV_OPERATION_HANDLE  session_handle,
        NAV_SESSION_PROPERTY *properties,
        NAV_USHORT num_properties_requested,
        NAV_USER_COOKIE user_ctx)
{
    NAV_PLYALIST_PARAMETERS *received_playlist_data;
    NAV_PLYALIST_CALLBACK_DATA *app = NULL;

    printf("\nentered inside Test_get_sessioncb\n");

    received_playlist_data = properties->data.aggr_data.data;
    app = received_playlist_data->application_mem.allocated_memory;

    printf("total count received is %d\n",app->total_count);
    printf("Index of the file is %d\n",app->index_of_file);

    printf("\nexiting from Test_get_sessioncb\n");

    return NAV_STATUS_OK;
}

NAV_API_STATUS CORE_DROID_BrowsingCallBack( NAV_OPERATION_HANDLE      browse_session_handle,
                                      void                      *browse_response,
                                      NAV_BROWSE_NOTIFY_TYPE    ntfy_type,
                                      NAV_API_TYPE              api_type,
                                      NAV_INT32                 upnp_error_code,
                                      NAV_USER_COOKIE           user_ctx )
{
    printf("entered inside Test_get_sessioncb");

    return NAV_STATUS_OK;
}


PARAMBAG_API_STATUS CORE_DROID_BrowsingSetParameter(PARAMBAG_PARAMETER_BAG param_bag)
{
    PARAMBAG_API_STATUS         parambag_status         =   PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER      param_setURL;
    PARAMBAG_BAG_PARAMETER      param_setLanguage;
    PARAMBAG_BAG_PARAMETER      param_DeviceType;

    do
    {
        /* Update Control URL */
        param_setURL.type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        param_setURL.data_type                   = PARAMBAG_PARAM_DATATYPE_STRING ;
        param_setURL.data.string_data.string     = (PARAMBAG_UBYTE *) CORE_DROID_NAV_BROWSE_CONTROL_URL;
        param_setURL.data.string_data.string_len = strlen(CORE_DROID_NAV_BROWSE_CONTROL_URL) + 1;

        parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_setURL, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
        	/*printf( "CORE_DROID_BrowsingSetParameter",
        	"!!!!! PARAMBAG_API_SetParameter - [Control URL] FAILED, parambag_status:[%u]", parambag_status));*/
        	printf("PARAMBAG_API_SetParameter - [Control URL] FAILED\n");
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        /* Update Accept Language */
        param_setLanguage.type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        param_setLanguage.data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        param_setLanguage.data.string_data.string     = (PARAMBAG_UBYTE *)"en";
        param_setLanguage.data.string_data.string_len =  8;

        parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_setLanguage, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            /*
	        printf( "CORE_DROID_BrowsingSetParameter",
	        "!!!!! PARAMBAG_API_SetParameter - [Accept Language] FAILED, parambag_status:[%u]", parambag_status));*/
	        printf("PARAMBAG_API_SetParameter - [Accept Language] FAILED\n");
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        /* Update Device Type */
        param_DeviceType.type           = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        param_DeviceType.data_type      = PARAMBAG_PARAM_DATATYPE_INT;
        param_DeviceType.data.int_value = (PARAMBAG_ULONG)DLNA_DMP;

        parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_DeviceType, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
        	/*printf( "CORE_DROID_BrowsingSetParameter",
        	"!!!!! PARAMBAG_API_SetParameter - [Device Type] FAILED, parambag_status:[%u]", parambag_status));*/
        	 printf("PARAMBAG_API_SetParameter - [Device Type] FAILED\n");
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
    }while(NAV_FALSE);

    return(parambag_status);
}


void TestNavigatorPlaylistFunctionality(void)
{
    NAV_USHORT                  status                  =   NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS         parambag_status         =   PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status        =   NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle;
    NAV_PARAM_SORT_CRITERIA     *sort_criteria          =   NULL;
    PARAMBAG_PARAMETER_BAG      param_bag;
    NAV_BROWSE_REQUEST          browse_request;
    PARAMBAG_BAG_PARAMETER      set_sort_criteria;
    NAV_USHORT                  count;
    NAV_SESSION_PROPERTY        properties;
    NAV_PLYALIST_PARAMETERS     playlist_params;
    NAV_STRING_DATA             parent_object_id;
    NAV_STRING_DATA             name_of_file;

    f_browsing_notify_type  =   NAV_BROWSE_NOT_OK;

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            /*printf( "Browsing_TestCase_1",
            "!!!!! PARAMBAG_API_Create FAILED, parambag_status:[%u]", parambag_status)); */
            printf("PARAMBAG_API_Create FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

         printf("parameter bag number in TestNavigatorPlaylistFunctionality is %d\n",param_bag);

        /* Function to set the values to the parambag  */
        parambag_status = CORE_DROID_BrowsingSetParameter(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        sort_criteria = (NAV_PARAM_SORT_CRITERIA *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            /*printf( "Browsing_TestCase_1",
            "!!! Memory Allocation failed - [sort_criteria]"));*/
            printf("Memory Allocation failed - [sort_criteria]\n");
            break;
        }
        sort_criteria->sort_order                 = NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort               = NAV_SORT_TITLE;
        set_sort_criteria.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        set_sort_criteria.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_sort_criteria.data.aggr_data.data     = (void *) sort_criteria;
        set_sort_criteria.data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_sort_criteria, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            /*printf( "Browsing_TestCase_1",
            "!!!!! PARAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]", parambag_status));*/
            printf("PARAMBAG_API_SetParameter - [Sort Criteria] FAILED\n");
            NAV_PORT_free(sort_criteria);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
    }while(NAV_FALSE);

    if(PARAMBAG_STATUS_OK == parambag_status)
    {
        /* Create Browse session */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, CORE_DROID_BrowsingCallBack);

        /*printf( "Browsing_TestCase_1",
        "NAVIGATOR_API_BrowseCreateSession - navigator_status:[%u]", navigator_status));*/

        printf("NAVIGATOR_API_BrowseCreateSession - navigator_status:[%u]",navigator_status);

        if(NAV_STATUS_OK == navigator_status)
        {
            parent_object_id.string = "0/4/84/159";
            parent_object_id.string_len = 11;

            name_of_file.string = "IMG_2263";
            name_of_file.string_len = 9;

            playlist_params.sort_values = NULL;
            playlist_params.number_of_sort_types = 0;
            playlist_params.type_of_data_to_search = CDS_PHOTO;
            playlist_params.parent_object_id = parent_object_id;
            playlist_params.name_of_file = name_of_file;
            //playlist_params.application_mem.allocated_memory = &playlist_response;
            playlist_params.application_mem.allocate_size = sizeof(NAV_PLYALIST_CALLBACK_DATA);

            properties.type = NAV_SESSION_PROPERTY_BROWSE_PLAYLIST_PARAMS;
            ((properties.data).aggr_data).data    = &playlist_params;
            ((properties.data).aggr_data).data_len = sizeof(playlist_params);

            navigator_status = NAVIGATOR_API_GetSessionProperties(NAV_SESSION_TYPE_BROWSE_SESSION,
                                               session_handle,
                                               &properties,
                                               1,
                                               Test_get_sessioncb);


            printf("NAVIGATOR_API_GetSessionProperties - navigator_status:[%u]",navigator_status);
        }
    }

    return ;
}


void Suite1_SetParam_TestCase_1()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];

    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;

    //disp_line_seperator("Suite1_SetParam_TestCase_1() - LVP setparam ");

    printf("inside Suite1_SetParam_TestCase_1\n");       

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        printf("PARAMBAG_API_Create: status:[0x%x]", status);
        //TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);
      

        /* Update Control URL */
       pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_SET_PARAM_LVP_AT_SERVER ;
       pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_INT ;
       pb_parameter_arr_set[0].data.int_value              =     0;
       
       status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
       printf("PARAMBAG_API_SetParameter: Set Param : status:[0x%x]", status);
       //TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Control URL */
        pb_parameter_arr_set[1].type                        =     NAV_PARAM_TYPE_SET_PARAM_LVP_STR_CONTROL_URL ;
        pb_parameter_arr_set[1].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[1].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.77.240:42200/upnp/control/x_tversity_metadata";
        pb_parameter_arr_set[1].data.string_data.string_len =     strlen("http://10.201.77.240:42200/upnp/control/x_tversity_metadata");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        printf("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status);
        //TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[2].type         =     NAV_PARAM_TYPE_SET_PARAM_LVP_STR_OBJECT_ID;
        pb_parameter_arr_set[2].data_type    =     PARAMBAG_PARAM_DATATYPE_STRING;        
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"0/3/424/428";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("0/3/424/428");


        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        printf("PARAMBAG_API_SetParameter: Set Param - Object ID: status:[0x%x]", status);
        //TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_SET_PARAM_LVP_INT_LVP;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     120000;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        printf("PARAMBAG_API_SetParameter: Set Param - LVP : status:[0x%x]", status);
        //TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Initializations */
        BrCallBackFunc = NAV_SOAP_SetParamUpnpCallBack; /*Assign Browse response callback function */

        
        status = NAVIGATOR_API_SetParameter(0,0, param_bag, BrCallBackFunc, 1);
      
        if(NAV_STATUS_OK == status)
        {
            printf("=== PASSED: Suite1_Browsing_TestCase_14: NAVIGATOR_API_SetParameter() ");
        }
        else
        {
            printf("=== FAILED: Suite1_Browsing_TestCase_14: NAVIGATOR_API_SetParameter() status = %d",status);
        }
        OSTimeDly(1000);
 
    }while(NAV_FALSE); 
    
}



/****************************************************** BROWSE API *************************************************************/
static void disp_line_seperator(char * pstr)
{
    printf("\r\n********************************* %s *********************************\r\n", pstr);
}

static void disp_subline_seperator(void)
{
    printf("\r\n******************************************************************\r\n");
}

static void disp_upnp_cds_object(NAV_UPNP_CDS_OBJECT * p_cds_object)
{
    printf("\r\nID : %s\r\nParent ID : %s\r\nGrand Parent ID : %s \r\nTitle : %s\r\nWrite Status : %s\r\nIcon : %s \r\nRestricted : %d\r\nObject Creator:%s\r\n ",
            p_cds_object->id, p_cds_object->parent_id, p_cds_object->grand_parent_id,
            p_cds_object->title, p_cds_object->write_status, p_cds_object->icon,
            p_cds_object->restricted, p_cds_object->creator);
}

static void disp_upnp_cds_item(NAV_UPNP_CDS_ITEM * p_upnp_cds_item)
{
    printf("\r\nres:%s\r\nRef ID:%s\n", p_upnp_cds_item->res, p_upnp_cds_item->ref_id);

}

static void disp_upnp_cds_audio_item(NAV_UPNP_CDS_AUDIO_ITEM * p_upnp_cds_audio_item)
{
    printf("\r\nObject Type: CDS_AUDIO_ITEM\r\nBit Rate : %ld\r\nDuration : %ld\r\nDescription : %s\r\nGenre : %s\r\nlanguage : %s\r\nlong description:%s\r\npublisher : %s\r\nRelation : %s\r\nRights : %s\r\n",
            p_upnp_cds_audio_item->bitrate, 
            p_upnp_cds_audio_item->duration,
            p_upnp_cds_audio_item->description,
            p_upnp_cds_audio_item->genre,
            p_upnp_cds_audio_item->language,
            p_upnp_cds_audio_item->long_description,
            p_upnp_cds_audio_item->publisher,
            p_upnp_cds_audio_item->relation,
            p_upnp_cds_audio_item->rights
          );   
}

static void disp_upnp_cds_image_item(NAV_UPNP_CDS_IMAGE_ITEM * p_upnp_cds_image_item)
{   
    printf("Long Description:%s\r\nStorage Medium:%s\r\nDescription:%s\r\nPublisher:%s\r\nDate:%s\r\nRights:%s\r\nRating:%d\r\nSize:%ld\r\n",
            p_upnp_cds_image_item->long_description,
            p_upnp_cds_image_item->storage_medium,
            p_upnp_cds_image_item->description,
            p_upnp_cds_image_item->publisher,
            p_upnp_cds_image_item->date,
            p_upnp_cds_image_item->rights,
            p_upnp_cds_image_item->rating,
            p_upnp_cds_image_item->size
          );
}


static void disp_upnp_cds_album(NAV_UPNP_CDS_ALBUM * p_upnp_cds_album)
{
    printf("Language:%s\r\nStorage Medium:%s\r\nDescription:%s\r\nLong Description:%s\r\nPublisher:%s\r\nContributor:%s\r\nDate:%s\r\nRelation:%s\r\nRights:%s\r\n",
            p_upnp_cds_album->language,
            p_upnp_cds_album->storage_medium,
            p_upnp_cds_album->description,
            p_upnp_cds_album->long_description,
            p_upnp_cds_album->publisher,
            p_upnp_cds_album->contributor,
            p_upnp_cds_album->date,
            p_upnp_cds_album->relation,
            p_upnp_cds_album->rights
          );
}

static void disp_upnp_cds_container(NAV_UPNP_CDS_CONTAINER * p_upnp_cds_container)
{
    printf("Child Count:%d\r\nCreate Class:%s\r\nSearch Class:%s\r\n",                        
            p_upnp_cds_container->child_count,
            p_upnp_cds_container->create_class,
            p_upnp_cds_container->search_class);    
}

static void disp_nav_resp_object(NAV_OBJECT * p_nav_object)
{
    printf("\r\nDisplaying Response Objects");
    switch(p_nav_object->type)
    {
        case CDS_CONTAINER:
            printf("\r\nObject Type: CDS_CONTAINER");
            disp_upnp_cds_container(& (p_nav_object->generic_object.container) );
            disp_upnp_cds_object(& (p_nav_object->generic_object.container.object) );
            break;

        case PRIVATE_VIDEO_ROOT:
        case PRIVATE_IMAGE_ROOT:
        case PRIVATE_AUDIO_ROOT: 
        case PRIVATE_FOLDER_ROOT:    
        case PRIVATE_INTERNET_ROOT:    
        case CDS_STORAGE_FOLDER:
            printf("Object Type (%d): STORAGE_FOLDER / PRIVATE FOLDERS\r\nstorage_used:%s\r\nChild Count:%d\r\nCreate Class:%s\r\nSearch Class:%s\r\nSearchable:%d\r\nRestricted:%d ", 
                    p_nav_object->type,
                    p_nav_object->generic_object.storage_folder.storage_used,
                    p_nav_object->generic_object.storage_folder.container.child_count,
                    p_nav_object->generic_object.storage_folder.container.create_class,
                    p_nav_object->generic_object.storage_folder.container.search_class,
                    p_nav_object->generic_object.storage_folder.container.searchable,
                    p_nav_object->generic_object.storage_folder.container.restricted
                  );    
            disp_upnp_cds_object(& (p_nav_object->generic_object.storage_folder.container.object) );
            break;

        case CDS_ITEM:                 
            printf("\r\nObject Type: CDS_ITEM");
            disp_upnp_cds_item(& (p_nav_object->generic_object.item) );             
            disp_upnp_cds_object(& (p_nav_object->generic_object.item.object) );
            break;

        case CDS_AUDIO_ITEM:
            printf("\r\nObject Type: CDS_AUDIO_ITEM\r\n");
            disp_upnp_cds_audio_item( & (p_nav_object->generic_object.audio_item) );

            disp_upnp_cds_item(& (p_nav_object->generic_object.audio_item.item) );

            disp_upnp_cds_object(& (p_nav_object->generic_object.audio_item.item.object) );
            break;

        case CDS_MUSIC_TRACK:
            printf("\r\nObject Type: CDS_MUSIC_TRACK\r\nAlbum: %s\r\nArtist: %s\r\nContributor: %s\r\nDate: %s\r\nOrg TrackNumber: %s\r\nPlaylist: %s\r\nStorage Medium: %s\r\n",
                    p_nav_object->generic_object.music_track.album,
                    p_nav_object->generic_object.music_track.artist,
                    p_nav_object->generic_object.music_track.contributor,
                    p_nav_object->generic_object.music_track.date,
                    p_nav_object->generic_object.music_track.original_track_number,
                    p_nav_object->generic_object.music_track.playlist,
                    p_nav_object->generic_object.music_track.storage_medium
                  );
            disp_upnp_cds_audio_item(& (p_nav_object->generic_object.music_track.audio_item) );

            disp_upnp_cds_item ( (NAV_UPNP_CDS_ITEM *)(&(p_nav_object->generic_object.music_track.audio_item.item)) );

            disp_upnp_cds_object( (NAV_UPNP_CDS_OBJECT *) (&(p_nav_object->generic_object.music_track.audio_item.item.object)) );

            break;

        case CDS_VIDEO_ITEM:
            printf("\r\nObject Type: CDS_VIDEO_ITEM\r\nActor:%s\r\nGenre:%s\r\nLong Desc:%s\r\nProducer:%s\r\nDirector:%s\r\nDescription:%s\r\nPublisher:%s\r\nLanguage:%s\r\nRelation:%s\r\nDuration:%ld\r\nBitRate:%ld\r\nRating:%d\r\n",
                    p_nav_object->generic_object.video_item.actor,
                    p_nav_object->generic_object.video_item.genre,
                    p_nav_object->generic_object.video_item.long_description,
                    p_nav_object->generic_object.video_item.producer,
                    p_nav_object->generic_object.video_item.director,
                    p_nav_object->generic_object.video_item.description,
                    p_nav_object->generic_object.video_item.publisher,
                    p_nav_object->generic_object.video_item.language,
                    p_nav_object->generic_object.video_item.relation,
                    p_nav_object->generic_object.video_item.duration,
                    p_nav_object->generic_object.video_item.bitrate,
                    p_nav_object->generic_object.video_item.rating );

            disp_upnp_cds_item ( (NAV_UPNP_CDS_ITEM *)(&(p_nav_object->generic_object.video_item.item)) );

            disp_upnp_cds_object( (NAV_UPNP_CDS_OBJECT *) (&(p_nav_object->generic_object.video_item.item.object)) );

            break;


        case CDS_PHOTO:
            printf("\r\nObject Type:CDS_PHOTO:\r\nAlbum :%s\r\n",
                    p_nav_object->generic_object.photo.album);

            disp_upnp_cds_image_item((NAV_UPNP_CDS_IMAGE_ITEM *) (&(p_nav_object->generic_object.photo.image_item)));

            disp_upnp_cds_item ( (NAV_UPNP_CDS_ITEM *)(&(p_nav_object->generic_object.photo.image_item.item)) );

            disp_upnp_cds_object( (NAV_UPNP_CDS_OBJECT *) (&(p_nav_object->generic_object.photo.image_item.item.object)) );

            break;

        case CDS_PHOTO_ALBUM:            
            printf("\r\nObject Type: CDS_PHOTO_ALBUM");

            disp_upnp_cds_album( (NAV_UPNP_CDS_PHOTO_ALBUM *) (&(p_nav_object->generic_object.photo_album.album)));            
            disp_upnp_cds_container(& (p_nav_object->generic_object.photo_album.album.container) );
            disp_upnp_cds_object(& (p_nav_object->generic_object.photo_album.album.container.object) );

            break;


        default :
            printf("\r\n APPLICATION: Default Case: Object Type: %d", p_nav_object->type);

    }
}



NAV_API_STATUS NAV_Test_SearchCallBack(NAV_OPERATION_HANDLE  search_session_handle,
        void *search_response,
        NAV_SEARCH_NOTIFY_TYPE ntfy_type,
        NAV_API_TYPE api_type,
        NAV_SHORT upnp_error_code,
        NAV_USER_COOKIE user_ctx)
{
    NAV_UBYTE   i = 0;
    NAV_SEARCH_RESPONSE * p_search_resp = NULL;
    NAV_API_STATUS                 status    =    NAV_STATUS_NOT_OK;

    printf("\r\nAPPLICATION: Inside Search Response Callback function: NavigatorSearchrCallBack() [SessionID:0x%lx - Status:%d - Error Code:%d]", 
            search_session_handle, ntfy_type, upnp_error_code);

    p_search_resp = (NAV_SEARCH_RESPONSE *) search_response;

    do
    {
        if(NULL == p_search_resp)
        {
            printf("\r\nAPPLICATION: Search response structure is NULL");
            break;
        }

        printf("\r\nAPPLICATION: Search Operation Response: [Error Code:%d - Status:%d - UserCtx:%d]", 
                upnp_error_code, ntfy_type, user_ctx);
        if(200 == upnp_error_code)
        {/* Display only in success case */
            printf("\r\nAPPLICATION: Total Number of Objects in Search Response:%ld\nNumber of Objects Returned:%ld (Containers:%d - Items:%d)\n UpdateId:%d\r\n", 
                    p_search_resp->total_count, p_search_resp->number_returned,
                    p_search_resp->containers_returned, 
                    p_search_resp->items_returned,
                    p_search_resp->update_id);

            if(NULL == p_search_resp->p_dlna_object) 
            {            
                printf("\r\nAPPLICATION: Search Operation Failed........");
                break;
            }

            /* Display Respone parameters */
            for(i = 0; i < p_search_resp->number_returned; i++)
            {
                disp_nav_resp_object( ((NAV_OBJECT *)(&(p_search_resp->p_dlna_object[i]))) );
            }
        }
        
    }while(0);

    if (NULL!= (&(p_search_resp->p_dlna_object)))
        free(&(p_search_resp->p_dlna_object));

    return NAV_STATUS_OK;
}

/*******************************************************************************
*
*  Function Name   : Search_0001_SearchingWithValidParams
*
*  Description     : Test to initiating the search operation with valid parameters.
*
*  Steps           : 1) Set the parambag with all required parameters for browsing
*                    2) Creating the search session and browsing to the root container
*                    3) Counting the items and containers in the root container.
*                    4) Destroying the created search session and parambag
*
*  Parameters      : NONE
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
void Search_0001_SearchFromRoot()
{
    NAV_API_STATUS              status              =   NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle;
    NAV_SEARCH_REQUEST          search_request;
    PARAMBAG_BAG_PARAMETER      set_param;
    NAV_USHORT                  count;
    PARAMBAG_PARAMETER_BAG      param_bag           =   PARAMBAG_INVALID_HANDLE;


    NAV_SEARCH_REQD_ASSET_TYPE  reqd_asset_type;
    NAV_SEARCH_SORT_CRITERIA    sort_criteria;
    NAV_SEARCH_REQD_FILTERS     filter_criteria;
    NAV_SEARCH_SEARCH_CRITERIA  search_criteria;
    NAV_SEARCH_CONFIGURATION    search_configuration;
    NAV_UBYTE                   search_capabilities[50]={0,};    
    NAV_UBYTE                   sort_capabilities[50]={0,};
    

        
    printf("inside Search_0001_SearchFromRoot \n");

    memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));
    memset(&search_request,0x0,sizeof(NAV_SEARCH_REQUEST));

    //f_browsing_notify_type  =   NAV_SEARCH_NOT_OK;

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf("Search_0001_SearchFromRoot PARAMBAG_API_Create FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
        
        g_param_bag = param_bag;

        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, PARAMBAG_INVALID_HANDLE, NAV_Test_SearchCallBack);

        printf("Search_0001_SearchFromRoot  NAVIGATOR_API_CreateSearchSession status = %d\n",navigator_status);

        g_session_handle = session_handle;


        reqd_asset_type.no_of_values = 2;
        reqd_asset_type.reqd_asset_type = NAV_PORT_malloc(2*sizeof(NAV_OBJECT_TYPE));
        reqd_asset_type.logical_operator = NAV_PORT_malloc(2*sizeof(NAV_LOGICAL_OPERATOR));
        reqd_asset_type.reqd_asset_type[0] = CDS_VIDEO_ITEM;
        reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_OR;
        reqd_asset_type.reqd_asset_type[1] = CDS_PHOTO;
        reqd_asset_type.logical_operator[1] = NAV_LOGICAL_OP_NONE;

        //printf("reqd_asset_type.reqd_asset_type[0] = %d\n",reqd_asset_type.reqd_asset_type[0]);
        //printf("reqd_asset_type.reqd_asset_type[1] = %d\n",reqd_asset_type.reqd_asset_type[1]);

        
        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &reqd_asset_type;
        set_param.data.aggr_data.data_len = sizeof(reqd_asset_type);

        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0001_SearchFromRoot PARAMBAG_API_SetParameter - [Sort Criteria] FILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
        
        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        sort_criteria.no_of_values = 1;
        sort_criteria.sort_by = NAV_PORT_malloc(1*sizeof(NAV_PARAM_SORT_TYPE));
        sort_criteria.sort_by[0] = NAV_SORT_TITLE;
        sort_criteria.sort_order = NAV_PORT_malloc(1*sizeof(NAV_PARAM_SORT_ORDER));
        sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;      
              
        
        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &sort_criteria;
        set_param.data.aggr_data.data_len = sizeof(sort_criteria);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0001_SearchFromRoot RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        filter_criteria.no_of_values = 1;
        filter_criteria.filter_type = NAV_PORT_malloc(1*sizeof(NAV_PARAM_FILTER_TYPE));
        filter_criteria.filter_type[0] = NAV_FILTER_ALL;        
       
        
        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_FILTERS;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &filter_criteria;
        set_param.data.aggr_data.data_len = sizeof(filter_criteria);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0001_SearchFromRoot RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        search_criteria.no_of_values = 1;
        
        search_criteria.search_by = NAV_PORT_malloc(1*sizeof(NAV_PARAM_SEARCH_CRITERIA));
        search_criteria.search_by[0] = NAV_SEARCH_TITLE;
       
        search_criteria.operator = NAV_PORT_malloc(1*sizeof(NAV_OPERATOR));
        search_criteria.operator[0] = NAV_OPERATOR_CONTAINS;

        search_criteria.value = (char **)NAV_PORT_malloc(1*sizeof(char *));        
        search_criteria.value[0] = NAV_PORT_malloc(100);
        strcpy(search_criteria.value[0],"s");

        search_criteria.logical_operator = NAV_PORT_malloc(1*sizeof(NAV_LOGICAL_OPERATOR));
        search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;        

        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &search_criteria;
        set_param.data.aggr_data.data_len = sizeof(search_criteria);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0001_SearchFromRoot RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        //strcpy(search_configuration.object_id,"0/3/424");
        //strcpy(search_configuration.object_id,"0");
        strcpy(search_configuration.url,"http://10.201.77.240:42200/upnp/control/content_directory");
        search_configuration.search_lang = NAV_LANGUAGE_ENGLISH;

        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_CONFIGURATION;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &search_configuration;
        set_param.data.aggr_data.data_len = sizeof(search_configuration);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0001_SearchFromRoot RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
        
        search_request.starting_index = 0;
        search_request.requested_count = 1;


        search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * search_request.requested_count);
        if(NULL != search_request.application_mem.allocated_memory)
        {
            search_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * search_request.requested_count);

        }     

        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        /* Update Accept Language */
        set_param.type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        set_param.data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        set_param.data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        set_param.data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        
        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));


        /* Update Device Type */
        set_param.type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        set_param.data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        set_param.data.int_value   =     DLNA_DMP;
    
        status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        

        status = NAVIGATOR_API_Search(session_handle, param_bag, &search_request, 19);

        printf("NAVIGATOR_API_Search status = %d\n",status);   
           

        
    }while(NAV_FALSE);

    return(status);
}

void Search_0002_SearchFromContainers()
{
    NAV_API_STATUS              status              =   NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS         parambag_status     =   PARAMBAG_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle;
    NAV_SEARCH_REQUEST          search_request;
    PARAMBAG_BAG_PARAMETER      set_param;
    NAV_USHORT                  count;
    PARAMBAG_PARAMETER_BAG      param_bag           =   PARAMBAG_INVALID_HANDLE;


    NAV_SEARCH_REQD_ASSET_TYPE  reqd_asset_type;
    NAV_SEARCH_SORT_CRITERIA    sort_criteria;
    NAV_SEARCH_REQD_FILTERS     filter_criteria;
    NAV_SEARCH_SEARCH_CRITERIA  search_criteria;
    NAV_SEARCH_CONFIGURATION    search_configuration;
    NAV_UBYTE                   search_capabilities[50]={0,};    
    NAV_UBYTE                   sort_capabilities[50]={0,};
    

        
    printf("inside Search_0002_SearchFromContainers status \n");

    memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));
    memset(&search_request,0x0,sizeof(NAV_SEARCH_REQUEST));

    //f_browsing_notify_type  =   NAV_SEARCH_NOT_OK;

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf("Search_0002_SearchFromContainers PARAMBAG_API_Create FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
        
        g_param_bag = param_bag;

        navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle, PARAMBAG_INVALID_HANDLE, NAV_Test_SearchCallBack);

        printf("Search_0002_SearchFromContainers NAVIGATOR_API_CreateSearchSession status = %d\n",navigator_status);

        g_session_handle = session_handle;


        reqd_asset_type.no_of_values = 2;
        reqd_asset_type.reqd_asset_type = NAV_PORT_malloc(2*sizeof(NAV_OBJECT_TYPE));
        reqd_asset_type.logical_operator = NAV_PORT_malloc(2*sizeof(NAV_LOGICAL_OPERATOR));
        reqd_asset_type.reqd_asset_type[0] = CDS_VIDEO_ITEM;
        reqd_asset_type.logical_operator[0] = NAV_LOGICAL_OP_OR;
        reqd_asset_type.reqd_asset_type[1] = CDS_PHOTO;
        reqd_asset_type.logical_operator[1] = NAV_LOGICAL_OP_NONE;

        //printf("reqd_asset_type.reqd_asset_type[0] = %d\n",reqd_asset_type.reqd_asset_type[0]);
        //printf("reqd_asset_type.reqd_asset_type[1] = %d\n",reqd_asset_type.reqd_asset_type[1]);

        
        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_REQD_ASSET_TYPE;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &reqd_asset_type;
        set_param.data.aggr_data.data_len = sizeof(reqd_asset_type);

        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0002_SearchFromContainers PARAMBAG_API_SetParameter - [Sort Criteria] FILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
        
        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        sort_criteria.no_of_values = 1;
        sort_criteria.sort_by = NAV_PORT_malloc(1*sizeof(NAV_PARAM_SORT_TYPE));
        sort_criteria.sort_by[0] = NAV_SORT_TITLE;
        sort_criteria.sort_order = NAV_PORT_malloc(1*sizeof(NAV_PARAM_SORT_ORDER));
        sort_criteria.sort_order[0] = NAV_SORT_ASCENDING;
        
        //printf("sort_criteria.sort_by[0] = %d\n",sort_criteria.sort_by[0]);
        //printf("sort_criteria.sort_order[0] = %d\n",sort_criteria.sort_order[0]);
        
        
        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &sort_criteria;
        set_param.data.aggr_data.data_len = sizeof(sort_criteria);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0002_SearchFromContainers RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        filter_criteria.no_of_values = 1;
        filter_criteria.filter_type = NAV_PORT_malloc(1*sizeof(NAV_PARAM_FILTER_TYPE));
        filter_criteria.filter_type[0] = NAV_FILTER_ALL;
        
        //printf("filter_criteria.sort_by[0] = %d\n",filter_criteria.sort_by[0]);
        //printf("filter_criteria.sort_order[0] = %d\n",filter_criteria.sort_order[0]);
        
        
        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_FILTERS;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &filter_criteria;
        set_param.data.aggr_data.data_len = sizeof(filter_criteria);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0002_SearchFromContainers RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        search_criteria.no_of_values = 1;
        
        search_criteria.search_by = NAV_PORT_malloc(1*sizeof(NAV_PARAM_SEARCH_CRITERIA));
        search_criteria.search_by[0] = NAV_SEARCH_TITLE;
       
        search_criteria.operator = NAV_PORT_malloc(1*sizeof(NAV_OPERATOR));
        search_criteria.operator[0] = NAV_OPERATOR_CONTAINS;

        //printf("search_criteria.operator[0] = %d\n",search_criteria.operator[0]);


        search_criteria.value = (char **)NAV_PORT_malloc(1*sizeof(char *));        
        search_criteria.value[0] = NAV_PORT_malloc(100);
        strcpy(search_criteria.value[0],"ava");

        search_criteria.logical_operator = NAV_PORT_malloc(1*sizeof(NAV_LOGICAL_OPERATOR));
        search_criteria.logical_operator[0] = NAV_LOGICAL_OP_NONE;        


        //printf("search_criteria.value[0] = %s\n",search_criteria.value[0]);   
        
        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &search_criteria;
        set_param.data.aggr_data.data_len = sizeof(search_criteria);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0002_SearchFromContainers RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }

        strcpy(search_configuration.object_id,"0/3/785");
        //strcpy(search_configuration.object_id,"0");
        strcpy(search_configuration.url,"http://10.201.77.240:42200/upnp/control/content_directory");
        search_configuration.search_lang = NAV_LANGUAGE_ENGLISH;

        set_param.type                    = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_CONFIGURATION;
        set_param.data_type               = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        set_param.data.aggr_data.data     = (void *) &search_configuration;
        set_param.data.aggr_data.data_len = sizeof(search_configuration);
        
        /* API to set the parameters to the parambag */
        parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            printf( "Search_0002_SearchFromContainers RAMBAG_API_SetParameter - [Sort Criteria] FAILED, parambag_status:[%u]\n", parambag_status);
            parambag_status = PARAMBAG_STATUS_NOT_OK;
            break;
        }
        
        search_request.starting_index = 0;
        search_request.requested_count = 2;


        search_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * search_request.requested_count);
        if(NULL != search_request.application_mem.allocated_memory)
        {
            search_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * search_request.requested_count);

        }     
        
        memset(&set_param,0x0,sizeof(PARAMBAG_BAG_PARAMETER));

        /* Update Accept Language */
        set_param.type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        set_param.data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        set_param.data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        set_param.data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);
        
        /* Update Device Type */
        set_param.type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        set_param.data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        set_param.data.int_value   =     DLNA_DMP;
    
        status = PARAMBAG_API_SetParameter(param_bag, &set_param, 1);

        status = NAVIGATOR_API_Search(session_handle, param_bag, &search_request, 19);

        printf("NAVIGATOR_API_Search status = %d\n",status);   
           

        
    }while(NAV_FALSE);

    return(status);
}


void Search_0003_DestroySearchSessionAndParamBag()
{
    NAV_API_STATUS              navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle;
    NAV_API_STATUS                 status    =    NAV_STATUS_ASYNC;
    PARAMBAG_API_STATUS         parambag_status     =   PARAMBAG_STATUS_NOT_OK;


    status = NAVIGATOR_API_DestroySearchSession(g_session_handle);
    
    printf("NAVIGATOR_API_DestroySearchSession status = %d\n",status);
    
    parambag_status =  PARAMBAG_API_ParameterBagDestroy(g_param_bag);

    printf("PARAMBAG_API_ParameterBagDestroy status = %d\n",parambag_status);

}

void Search_0004_GetSearchCapabilities()
{
    NAV_API_STATUS              status              =   NAV_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle;  
    NAV_UBYTE                   search_capabilities[50]={0,};    
 
  
    printf("inside Search_0004_GetSearchCapabilitiess \n");


    navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle,
                                                        PARAMBAG_INVALID_HANDLE,
                                                        NAV_Test_SearchCallBack);

    printf("Search_0004_GetSearchCapabilitiess status = %d\n",navigator_status);



    NAVIGATOR_API_GetSearchCapabilities(
                                        session_handle,
                                        "http://10.201.77.240:42200/upnp/control/content_directory",
                                        &search_capabilities);

    printf("search_capabilities = %s\n",search_capabilities);

}


void Search_0005_GetSortCapabilities()
{
    NAV_API_STATUS              status              =   NAV_STATUS_NOT_OK;
    NAV_API_STATUS              navigator_status    =   NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        session_handle;  
    NAV_UBYTE                   sort_capabilities[50]={0,};
    

        
    printf("inside Search_0005_GetSortCapabilities \n");


    navigator_status = NAVIGATOR_API_CreateSearchSession(&session_handle,
                                                        PARAMBAG_INVALID_HANDLE,
                                                        NAV_Test_SearchCallBack);

    printf("Search_0005_GetSortCapabilities status = %d\n",navigator_status);

    NAVIGATOR_API_GetSortCapabilities(
                                        session_handle,
                                        "http://10.201.77.240:42200/upnp/control/content_directory",
                                        &sort_capabilities);

    printf("search_capabilities = %s\n",sort_capabilities);
}


