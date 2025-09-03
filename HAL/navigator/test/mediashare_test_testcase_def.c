/*****************************************************************************
 *    File name : Mediashare_test_testcase_def.c
 *    Purpose      : This file contains testcase definitions.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <ucos.h>

/* parameter bag */
#include "parambagtypes.h"
#include "parambagapi.h"
#include "parambag_mgr.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_port.h"

/* C-Init */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* Mediashare test */
#include "mediashare_test_internal.h"

PARAMBAG_BAG_PARAMETER set_parameter[1024 * 1024];

/************************ Internal Function Prototypes ************************/
static void disp_line_seperator(char * pstr);
static void disp_subline_seperator(void);
static void disp_upnp_cds_object(NAV_UPNP_CDS_OBJECT * p_cds_object);
static void disp_upnp_cds_item(NAV_UPNP_CDS_ITEM * p_upnp_cds_item);
static void disp_upnp_cds_audio_item(NAV_UPNP_CDS_AUDIO_ITEM * p_upnp_cds_audio_item);
static void disp_upnp_cds_image_item(NAV_UPNP_CDS_IMAGE_ITEM * p_upnp_cds_image_item);
static void disp_nav_resp_object(NAV_OBJECT * p_nav_object);
static void disp_upnp_cds_album(NAV_UPNP_CDS_ALBUM * p_upnp_cds_album);

static void Browse_RootContainer_MetaData(NAV_OPERATION_HANDLE  session_handle);
static void Browse_RootContainer_SubContainers(NAV_OPERATION_HANDLE  session_handle);
static void Browse_NthContainer_MetaData(NAV_OPERATION_HANDLE session_handle);
static void Browse_NthContainer_AudioItemList(NAV_OPERATION_HANDLE session_handle);
static void Browse_NthContainer_VideoItemList(NAV_OPERATION_HANDLE session_handle);
static void Browse_AudioItem_MetaData(NAV_OPERATION_HANDLE session_handle);
static void Browse_NthContainer_ImageItemList(NAV_OPERATION_HANDLE session_handle);
static void Browse_VideoItem_MetaData(NAV_OPERATION_HANDLE session_handle);
static void Browse_ImageItem_MetaData(NAV_OPERATION_HANDLE session_handle);
static void Browse_AnyItems_SubContainer(NAV_OPERATION_HANDLE session_handle);
static void Browse_EmptyContainer_ItemList(NAV_OPERATION_HANDLE session_handle);
static void Browse_StorageContainer_ItemList(NAV_OPERATION_HANDLE session_handle);

void Suite1_SetParam_TestCase_1();


NAV_API_STATUS Test_BrowserCallBack(NAV_OPERATION_HANDLE  browse_session_handle,
        void *browse_response,
        NAV_BROWSE_NOTIFY_TYPE ntfy_type,
        NAV_API_TYPE api_type,
        NAV_SHORT upnp_error_code,
        NAV_USER_COOKIE user_ctx);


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

NAV_API_STATUS Test_BrowserCallBack(NAV_OPERATION_HANDLE  browse_session_handle,
        void *browse_response,
        NAV_BROWSE_NOTIFY_TYPE ntfy_type,
        NAV_API_TYPE api_type,
        NAV_SHORT upnp_error_code,
        NAV_USER_COOKIE user_ctx)
{
    NAV_UBYTE   i = 0;
    NAV_BROWSE_RESPONSE * p_browse_resp = NULL;

    printf("\r\nAPPLICATION: Inside Browser Response Callback function: NavigatorBrowserCallBack() [SessionID:0x%lx - Status:%d - Error Code:%d]", 
            browse_session_handle, ntfy_type, upnp_error_code);

    p_browse_resp = (NAV_BROWSE_RESPONSE *) browse_response;

    do
    {
        if(NULL == p_browse_resp)
        {
            printf("\r\nAPPLICATION: Browse response structure is NULL");
            break;
        }

        printf("\r\nAPPLICATION: Browse Operation Response: [Error Code:%d - Status:%d - UserCtx:%d]", 
                upnp_error_code, ntfy_type, user_ctx);
        if(200 == upnp_error_code)
        {/* Display only in success case */
            printf("\r\nAPPLICATION: Total Number of Objects in Browse Response:%ld\nNumber of Objects Returned:%ld (Containers:%d - Items:%d)\r\n", 
                    p_browse_resp->total_count, p_browse_resp->number_returned,
                    p_browse_resp->containers_returned, p_browse_resp->items_returned);

            if(NULL == p_browse_resp->p_dlna_object) 
            {            
                printf("\r\nAPPLICATION: Browse Operation Failed........");
                break;
            }

            /* Display Respone parameters */
            for(i = 0; i < p_browse_resp->number_returned; i++)
            {
                disp_nav_resp_object( ((NAV_OBJECT *)(&(p_browse_resp->p_dlna_object[i]))) );
            }
        }
    }while(0);

    return NAV_STATUS_OK;
}

NAV_API_STATUS Test_get_sessioncb(NAV_SESSION_TYPE         session_type,
        NAV_OPERATION_HANDLE  session_handle,
        NAV_SESSION_PROPERTY     *properties,
        NAV_USHORT             num_properties_requested)
{
    printf("\n =================Inside Test_GetSessionPropertiesCallBack==================== %d %ld\n",session_type, session_handle);
}



NAV_API_STATUS Test_DiscoveryCallback(NAV_OPERATION_HANDLE         discovery_session_handle,
        NAV_ULONG                 device_number,
        NAV_DEVICE_NOTIFY_TYPE ntfy_type,
        NAV_API_TYPE             api_type,
        NAV_USHORT             upnp_error_code)
{

    printf("\n Inside Test_DiscoveryCallback adding the device with device number %d... ",device_number);

}







/*--------------------------------
 *    Parameter Bag testcases
 *--------------------------------*/


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_1,
 * Parameter bag creation - Valid handle
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_1()
{
    PARAMBAG_API_STATUS     parambag_create_status, parambag_destroy_status;
    PARAMBAG_PARAMETER_BAG     param_bag;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_create_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_create_status));
    TEST_ASSERT_EQUAL(parambag_create_status, PARAMBAG_STATUS_OK);


    /* API to destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);


    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_OK == parambag_create_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC1: Parambag creation passed");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC1: Parambag creation failed");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_2,
 * Parameter bag creation - NULL handle
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_2()
{
    clock_t start,end;
    double timeelapsed;
    PARAMBAG_API_STATUS     parambag_status;
    PARAMBAG_PARAMETER_BAG     param_bag;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with the parametr as NULL */
    parambag_status = PARAMBAG_API_Create(NULL);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if(PARAMBAG_STATUS_INVALID_PARAMS == parambag_status)
    {
        TEST_PASS("=== PASSED:S1_TC2:ParameterBagCreate returns PARAMBAG_STATUS_INVALID_PARAMS ");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC2: ParameterBagCreate doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_3,
 * Parameter bag set parameter - valid value
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_3()
{
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;
    PARAMBAG_BAG_PARAMETER     set_parameter;
    PARAMBAG_BAG_PARAMETER     get_parameter;
    PARAMBAG_PARAMETER_BAG     param_bag;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter.type                 =     1;
    set_parameter.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    set_parameter.data.int_value    =     48;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, 1);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    get_parameter.type                 =    1;
    get_parameter.data.int_value    =     0;

    /* API to get the paremeters */
    parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, 1);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((set_parameter.type == get_parameter.type) && (set_parameter.data_type == get_parameter.data_type) && (set_parameter.data.int_value == get_parameter.data.int_value))
    {
        TEST_PASS("=== PASSED:S1_TC3: SetParameter & GetParameter matches!!!");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC3: SetParameter & GetParameter doesn't match");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_4,
 * Parameter bag set parameter - valid value
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_4()
{
    PARAMBAG_API_STATUS     parambag_status, parambag_set_status;
    PARAMBAG_BAG_PARAMETER     set_parameter, get_parameter;
    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_UBYTE             strng_data[]= "PARAMETER BAG TESTING";

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter.type                         =     2;
    set_parameter.data_type                 =     PARAMBAG_PARAM_DATATYPE_STRING;
    set_parameter.data.string_data.string    =     strng_data;
    set_parameter.data.string_data.string_len = sizeof(strng_data);

    /* API to set the paremeters */
    parambag_set_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, 1);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_set_status, PARAMBAG_STATUS_OK);

    get_parameter.type                         =     2;
    get_parameter.data.string_data.string    =     malloc(sizeof(strng_data));

    /* API to get the parameters */
    parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, 1);
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));

    /* API ot destroy the created parameter bag */
    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((set_parameter.type == get_parameter.type) && (set_parameter.data_type == get_parameter.data_type) && (!strcmp (set_parameter.data.string_data.string, get_parameter.data.string_data.string)))
    {
        TEST_PASS("=== PASSED:S1_TC4: SetParameter & GetParameter matches!!!");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC4: SetParameter & GetParameter doesn't match");
    }

    free(get_parameter.data.string_data.string);

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_5,
 * Parameter bag set parameter - NULL parameter check
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_5()
{

    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* NULL parameter check for the API parameter bag set parameter */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, NULL, NULL);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC5: SetParameter returns PARAMBAG_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC5: SetParameter doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_6,
 * Parameter bag get parameter - NULL parameter check
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_6()
{

    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* NULL parameter check for the API parameter bag get parameter */
    parambag_status = PARAMBAG_API_GetParameter(param_bag,NULL,NULL);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC6: GetParameter returns PARAMBAG_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC6: GetParameter doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_7,
 * Parameter bag get parameter - Data aggregate parameter check
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_7()
{

    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;
    PARAMBAG_BAG_PARAMETER     set_parameter_aggr;
    PARAMBAG_BAG_PARAMETER     get_parameter_aggr;
    PARAMBAG_UBYTE            no_of_params = 1;

    PARAMBAG_UBYTE aggr_data[]= "!@#$%^&*()_#$%^&*()_$%^&*()_@#$%^&*()_ASDFGHJK#$%^&*(RFC#WSX)OL)PL>{:?+";

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter_aggr.type                     =     3;
    set_parameter_aggr.data_type                 =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;
    set_parameter_aggr.data.aggr_data.data_len     =     strlen(aggr_data);
    set_parameter_aggr.data.aggr_data.data         =    aggr_data;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter_aggr, no_of_params);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    get_parameter_aggr.type                 = 3;
    get_parameter_aggr.data.aggr_data.data     = malloc(sizeof(aggr_data));

    /* API to get the parameters */
    parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter_aggr, no_of_params);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((set_parameter_aggr.type == get_parameter_aggr.type) && (set_parameter_aggr.data_type == get_parameter_aggr.data_type) && (set_parameter_aggr.data.aggr_data.data_len == get_parameter_aggr.data.aggr_data.data_len)&& (!strcmp (set_parameter_aggr.data.aggr_data.data, get_parameter_aggr.data.aggr_data.data)))
    {
        TEST_PASS("=== PASSED:S1_TC7: SetParameter & GetParameter matches!!!");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC7: SetParameter & GetParameter doesn't match");
    }

    free(get_parameter_aggr.data.aggr_data.data);

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_8,
 * Parameter bag get parameter - NULL parameter check in data aggregate
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_8()
{
    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;
    PARAMBAG_BAG_PARAMETER     set_parameter_aggr;
    PARAMBAG_UBYTE            no_of_params = 1;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter_aggr.type                     =     3;
    set_parameter_aggr.data_type                 =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;
    set_parameter_aggr.data.aggr_data.data_len     =     255;
    set_parameter_aggr.data.aggr_data.data         =    NULL;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter_aggr, no_of_params);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC8: SetParameter returns PARAMBAG_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC8: SetParameter doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();

}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_9,
 * Parameter bag - get parameter bag count
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_9()
{
    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;
    PARAMBAG_UBYTE             no_of_params, no_of_set_param = 1;
    PARAMBAG_BAG_PARAMETER     set_parameter;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    parambag_status = PARAMBAG_API_GetParameterCount(param_bag, &no_of_params);
    TEST_DBG_INFO(("no_of_params:[%u], parambag status:[0x%x]", no_of_params, parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter.type                 =     no_of_set_param;
    set_parameter.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    set_parameter.data.int_value    =     48;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag,&set_parameter, no_of_set_param);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* API to get the number of parameters */
    parambag_status = PARAMBAG_API_GetParameterCount(param_bag, &no_of_params);
    TEST_DBG_INFO(("no_of_params:[%u], parambag status:[0x%x]", no_of_params, parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_OK == parambag_status) && (no_of_set_param == no_of_params) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC9: GetParameterCount returns PARAMBAG_STATUS_OK");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC9:GetParameterCount doesn't return PARAMBAG_STATUS_OK");
    }

    TEST_DBG_FN_EXIT();

}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_10,
 * Parameter bag - get parameter bag count - NULL check
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_10()
{
    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;
    PARAMBAG_ULONG            no_of_params;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* API to get the number of parameters with NULL handle */
    parambag_status = PARAMBAG_API_GetParameterCount(param_bag, NULL);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    parambag_status = PARAMBAG_API_GetParameterCount(NULL, &no_of_params);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC10: GetParameterCount returns PARAMBAG_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC10:GetParameterCount doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();

}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_11,
 * Parameter bag - Copy Parambag
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_11()
{
    PARAMBAG_PARAMETER_BAG     param_bag, *dest_parambag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* API to copy the parambag */
    parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag,param_bag);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status, dest_parambag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(dest_parambag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC11: CopyParamBag returns PARAMBAG_STATUS_OK");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC11:CopyParamBag doesn't return PARAMBAG_STATUS_OK");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_12,
 * Parameter bag - Copy Parambag - NULL check
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_12()
{
    PARAMBAG_PARAMETER_BAG     param_bag, *dest_parambag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* API to copy the parambag */
    parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag, NULL);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    parambag_status = PARAMBAG_API_CopyParamBag(NULL, param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_INVALID_PARAMS == parambag_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC12: CopyParamBag returns PARAMBAG_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC12:CopyParamBag doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT()

}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_13,
 * Parameter bag - invalid  data_type
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_13()
{
    PARAMBAG_API_STATUS        parambag_status, parambag_destroy_status;
    PARAMBAG_BAG_PARAMETER     set_parameter, get_parameter;
    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_UBYTE            no_of_params = 1;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter.type             =     2;
    set_parameter.data_type     =     5;     /* Passing invalid data_type */

    /* API to set the paremeters  with invalid data_type */
    parambag_status = PARAMBAG_API_SetParameter(param_bag,&set_parameter, no_of_params);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));

    /* This condition check is for deciding this testcase PASS or FAIL */
    if(PARAMBAG_STATUS_INVALID_PARAMS == parambag_status)
    {
        TEST_PASS("=== PASSED:S1_TC13: SetParameter & GetParameter matches!!!");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC13: SetParameter & GetParameter doesn't match");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_14,
 * Parameter bag - Parambag destroy  - NULL parambag
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_14()
{
    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS        parambag_status;

    TEST_DBG_FN_ENTRY();

    /* Destroy the parameter bag with parameter as NULL */
    parambag_status = PARAMBAG_API_ParameterBagDestroy(NULL);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if(parambag_status == PARAMBAG_STATUS_INVALID_PARAMS)
    {
        TEST_PASS("=== PASSED:S1_TC14: ParameterBagDestroy returns PARAMBAG_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC14:ParameterBagDestroy doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();

}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_15,
 * Parameter bag - Parambag create exceeding PARAMBAG_MAX_PARAM_BAGS
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_15()
{
    PARAMBAG_PARAMETER_BAG     param_bag[MAX_PARAMBAG_CREATE_COUNT+1];
    PARAMBAG_API_STATUS     parambag_create_status, parambag_destroy_status;
    PARAMBAG_UBYTE             count, delete_count = 0;

    TEST_DBG_FN_ENTRY();

    for (count = 0; count <= MAX_PARAMBAG_CREATE_COUNT;count++)
    {
        /* Create a parameter bag 33 times with valid parameter */
        parambag_create_status = PARAMBAG_API_Create(&param_bag[count]);
        TEST_DBG_INFO(("count=[%u], parambag_create_status=[%u]", count, parambag_create_status));
        delete_count = count;
        if((count < MAX_PARAMBAG_CREATE_COUNT) && (PARAMBAG_STATUS_OK != parambag_create_status))
        {
            TEST_DBG_INFO(("CREATION FAILED : count=[%u], parambag_create_status=[%u]", count, parambag_create_status));
            break;
        }
        if(count >= PARAMBAG_MAX_PARAM_BAGS)
        {
            TEST_DBG_INFO(("PARAMBAG_API_Create - count=[%u], parambag_create_status:[0x%x]", count, parambag_create_status));
            TEST_ASSERT_EQUAL(parambag_create_status, PARAMBAG_STATUS_OUT_OF_RESOURCE);
        }
    }

    for (count = 0; count < delete_count; count++)
    {
        /* Destroy the created parameter bag */
        parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag[count]);
        TEST_DBG_INFO(("PARAMBAG_API_ParameterBagDestroy - count=[%u], parambag_destroy_status=[0x%x]", count, parambag_destroy_status));
        TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);
    }

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_OUT_OF_RESOURCE == parambag_create_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC15: PARAMBAG_API_Create returns PARAMBAG_STATUS_OUT_OF_RESOURCE");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC15:PARAMBAG_API_Create doesn't return PARAMBAG_STATUS_OUT_OF_RESOURCE");
    }


    TEST_DBG_FN_EXIT();

}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_16,
 * Parameter bag - Parambag destroy exceeding PARAMBAG_MAX_PARAM_BAGS
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_16()
{
    PARAMBAG_PARAMETER_BAG     param_bag[MAX_PARAMBAG_CREATE_COUNT+1];
    PARAMBAG_API_STATUS     parambag_status,parambag_status_destroy ;
    PARAMBAG_UBYTE             count;

    TEST_DBG_FN_ENTRY();

    for (count = 0; count < MAX_PARAMBAG_CREATE_COUNT;count++)
    {
        /* Create a parameter bag 32 times with valid parameter */
        parambag_status = PARAMBAG_API_Create(&param_bag[count]);
    }
    for (count = 0; count <= MAX_PARAMBAG_DESTROY_COUNT;count++)
    {
        /* Destroy the parameter bag 33 times */
        parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag[count]);

        if(count < MAX_PARAMBAG_DESTROY_COUNT)
        {
            TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);
            TEST_DBG_INFO(("parambag destroy status:[0x%x], count=[%d]", parambag_status, count));
        }
        if(count == MAX_PARAMBAG_DESTROY_COUNT)
        {
            TEST_DBG_INFO(("parambag status destroy:[0x%x], count=[%d]", parambag_status, count));
            TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);

            /* This condition check is for deciding this testcase PASS or FAIL */
            if(PARAMBAG_STATUS_INVALID_PARAMS == parambag_status)
            {

                TEST_PASS("=== PASSED:S1_TC16: PARAMBAG_API_ParameterBagDestroy returns PARAMBAG_STATUS_INVALID_PARAMS");
                break;
            }
            else
            {
                TEST_FAIL("=== FAILED:S1_TC16:PARAMBAG_API_ParameterBagDestroy doesn't return PARAMBAG_STATUS_INVALID_PARAMS");
            }

        }
    }

    TEST_DBG_FN_EXIT();

}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_17,
 * Parameter bag - Destroy the non-existant ParameterBag
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_17()
{
    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Destroy the created parameter bag */
    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Again destroy the same parameter bag */
    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_INVALID_PARAMS);


    /* This condition check is for deciding this testcase PASS or FAIL */
    if(PARAMBAG_STATUS_INVALID_PARAMS == parambag_status)
    {
        TEST_PASS("=== PASSED:S1_TC17: ParameterBagDestroy returns PARAMBAG_STATUS_OK");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC17:ParameterBagDestroy doesn't return PARAMBAG_STATUS_OK");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_18,
 * Parameter bag  - string exceeds 256 characters
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_18()
{

    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;
    PARAMBAG_BAG_PARAMETER     set_parameter_string;
    PARAMBAG_BAG_PARAMETER     get_parameter_string;
    PARAMBAG_UBYTE            no_of_params = 1;

    PARAMBAG_UBYTE            strng_data[]= "0123456AAAAAAAAAAAAAAAABBBBBBBBBBBBBBBBBCCCCCCCCCCCCCCCCDDDDDDDDDDDDDDDDDDDDDEEEEEEEEEEEEEEEEEEEEEEEEEFFFFFFFFFFFFFFFFFFFFFFFFGGGGGGGGGGGGGGGGGGGGGGHHHHHHHHHHHHHHHHIIIIIIIIIIIIIIIIIIIIII";

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter_string.type                             =     3;
    set_parameter_string.data_type                         =     PARAMBAG_PARAM_DATATYPE_STRING;
    set_parameter_string.data.string_data.string_len     =     strlen(strng_data);
    set_parameter_string.data.string_data.string         =    strng_data;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter_string, no_of_params);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    get_parameter_string.type                         = 3;
    get_parameter_string.data.string_data.string     = malloc(sizeof(strng_data));

    /* API to get the parameters */
    parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter_string, no_of_params);

    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Destroy the created parameter bag */
    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((set_parameter_string.type == get_parameter_string.type) && (set_parameter_string.data_type == get_parameter_string.data_type) && /*(set_parameter_string.data.string_data.string_len == get_parameter_string.data.string_data.string_len)&&*/ (!strcmp (set_parameter_string.data.string_data.string, get_parameter_string.data.string_data.string)))
    {
        TEST_PASS("=== PASSED:S1_TC18: SetParameter & GetParameter matches!!!");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC18: SetParameter & GetParameter doesn't match");
    }

    free(get_parameter_string.data.string_data.string);

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_19,
 * Parameter bag  -
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_19()
{

    PARAMBAG_PARAMETER_BAG     param_bag;
    PARAMBAG_API_STATUS     parambag_status, parambag_destroy_status;
    PARAMBAG_BAG_PARAMETER     set_int_parameter, set_string_parameter, set_aggr_parameter;
    PARAMBAG_BAG_PARAMETER     get_parameter;
    PARAMBAG_UBYTE            no_of_params = 3, count, *string;

    PARAMBAG_UBYTE            strng_data[]    =    "PARAMBAG_CUNIT_TESTCASE";
    PARAMBAG_UBYTE            aggr_data[]        =    "~!@#$%^&*()_+";


    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag with valid parameter */
    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create : parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_int_parameter.type                            =    1;
    set_int_parameter.data_type                        =    PARAMBAG_PARAM_DATATYPE_INT;
    set_int_parameter.data.int_value                =    25;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_int_parameter, no_of_params);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter : parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_string_parameter.type                             =     2;
    set_string_parameter.data_type                        =     PARAMBAG_PARAM_DATATYPE_STRING;
    set_string_parameter.data.string_data.string         =    strng_data;
    set_string_parameter.data.string_data.string_len     =     strlen(strng_data);


    printf("\n set_string_parameter.data.string_data.string = %s\n", set_string_parameter.data.string_data.string);
    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_string_parameter, no_of_params);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter : parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_aggr_parameter.type                         =     3;
    set_aggr_parameter.data_type                     =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;
    set_aggr_parameter.data.aggr_data.data_len        =     strlen(aggr_data);
    set_aggr_parameter.data.aggr_data.data            =    aggr_data;


    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_aggr_parameter, no_of_params);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter : parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    for(count = 1; count <= 3; count++)
    {
        get_parameter.type     =     count;
        switch(count)
        {
            case 1:
                parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, count);
                printf("\n type=%u, data_type=%u, value=%u \n", set_int_parameter.type, set_int_parameter.data_type, set_int_parameter.data.int_value);
                printf("\n type=%u, data_type=%u, value=%u \n", get_parameter.type,get_parameter.data_type,get_parameter.data.int_value);
                if((set_int_parameter.type == get_parameter.type) && (set_int_parameter.data_type == get_parameter.data_type) && (set_int_parameter.data.int_value == get_parameter.data.int_value))
                {
                    TEST_DBG_INFO(("SetParameter & GetParameter matches!!!, status:[0x%x]", parambag_status));
                }
                else
                {
                    TEST_DBG_INFO(("SetParameter & GetParameter doesn't match, status:[0x%x]", parambag_status));
                    parambag_status    =    PARAMBAG_STATUS_NOT_OK;

                }
                break;
            case 2:
                get_parameter.data.string_data.string = malloc(sizeof(strng_data));
                printf("\n set_string_parameter.data.string_data.string = %s\n", set_string_parameter.data.string_data.string);
                parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, count);
                printf("\n set_string_parameter.data.string_data.string = %s\n", set_string_parameter.data.string_data.string);

                printf("\nset_parameter_string.type=%u, set_parameter_string.data_type=%u, set_parameter_string.data.string_data.data_len=%u, set_parameter_string.data=%s\n",set_string_parameter.type, set_string_parameter.data_type, set_string_parameter.data.string_data.string_len, set_string_parameter.data.string_data.string);
                printf("\nget_parameter_string.type=%u, get_parameter_string.data_type=%u, get_parameter_string.data.string_data.data_len=%u, get_parameter_string.data=%s\n",get_parameter.type, get_parameter.data_type, get_parameter.data.string_data.string_len, get_parameter.data.string_data.string);

                if((set_string_parameter.type == get_parameter.type) && (set_string_parameter.data_type == get_parameter.data_type) && (set_string_parameter.data.string_data.string_len == get_parameter.data.string_data.string_len) && (!strcmp (set_string_parameter.data.string_data.string, get_parameter.data.string_data.string)))
                {
                    TEST_DBG_INFO(("SetParameter & GetParameter matches!!!, status:[0x%x]", parambag_status));
                }
                else
                {
                    TEST_DBG_INFO(("SetParameter & GetParameter doesn't match, status:[0x%x]", parambag_status));
                    parambag_status    =    PARAMBAG_STATUS_NOT_OK;
                }
                free(get_parameter.data.string_data.string);
                break;
            case 3:
                get_parameter.data.aggr_data.data = malloc(sizeof(aggr_data));
                parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, count);
                printf("\nset_parameter_aggr.type=%u, set_parameter_aggr.data_type=%u, set_parameter_aggr.data.aggr_data.data_len=%u, set_parameter_aggr.data=%s\n",set_aggr_parameter.type,set_aggr_parameter.data_type,set_aggr_parameter.data.aggr_data.data_len,set_aggr_parameter.data.aggr_data.data);
                printf("\nget_parameter_aggr.type=%u, get_parameter_aggr.data_type=%u, get_parameter_aggr.data.aggr_data.data_len=%u, get_parameter_aggr.data=%s\n",get_parameter.type,get_parameter.data_type,get_parameter.data.aggr_data.data_len,get_parameter.data.aggr_data.data);
                if((set_aggr_parameter.type == get_parameter.type) && (set_aggr_parameter.data_type == get_parameter.data_type) && (set_aggr_parameter.data.aggr_data.data_len == get_parameter.data.aggr_data.data_len)&& (!strcmp (set_aggr_parameter.data.aggr_data.data, get_parameter.data.aggr_data.data)))
                {
                    TEST_DBG_INFO(("SetParameter & GetParameter matches!!!, status:[0x%x]", parambag_status));
                }
                else
                {
                    TEST_DBG_INFO(("SetParameter & GetParameter doesn't match, status:[0x%x]", parambag_status));
                    parambag_status    =    PARAMBAG_STATUS_NOT_OK;
                }
                free(get_parameter.data.aggr_data.data);
                break;
        }
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            TEST_DBG_INFO(("FAILED,count=[%u], status:[0x%x]", count, parambag_status));
            break;
        }
    }

    parambag_destroy_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_destroy_status));
    TEST_ASSERT_EQUAL(parambag_destroy_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((PARAMBAG_STATUS_OK == parambag_status) && (PARAMBAG_STATUS_OK == parambag_destroy_status))
    {
        TEST_PASS("=== PASSED:S1_TC18: SetParameter & GetParameter matches!!!");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC18: SetParameter & GetParameter doesn't match");
    }

    TEST_DBG_FN_EXIT();

}

/*------------------------------------------------------------------------------------
 * Suite1_ParamBag_TestCase_20,
 * Parameter bag  - PARAMBAG_API_CopyParamBag - Match the parameters
 *------------------------------------------------------------------------------------
 */
void Suite1_ParamBag_TestCase_20()
{

    PARAMBAG_PARAMETER_BAG     param_bag, *dest_parambag;
    PARAMBAG_API_STATUS     parambag_status;
    PARAMBAG_BAG_PARAMETER     set_parameter, set_string_parameter;
    PARAMBAG_BAG_PARAMETER     get_parameter;
    PARAMBAG_UBYTE             strng_data[] = "PARAMBAG TESTCASES";

    TEST_DBG_FN_ENTRY();

    parambag_status = PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_parameter.type                            =    1;
    set_parameter.data_type                        =    PARAMBAG_PARAM_DATATYPE_INT;
    set_parameter.data.int_value                =    25;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_parameter, 1);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    parambag_status = PARAMBAG_API_CopyParamBag(&dest_parambag, param_bag);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status, dest_parambag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    set_string_parameter.type                        =    2;
    set_string_parameter.data_type                    =    PARAMBAG_PARAM_DATATYPE_STRING;
    set_string_parameter.data.int_value                =    strng_data;

    /* API to set the paremeters */
    parambag_status = PARAMBAG_API_SetParameter(param_bag, &set_string_parameter, 1);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    get_parameter.type                 =    1;
    get_parameter.data.int_value    =     0;

    /* API to get the parameters */
    parambag_status = PARAMBAG_API_GetParameter(dest_parambag, &get_parameter, 1);
    TEST_DBG_INFO(("parambag status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    parambag_status = PARAMBAG_API_ParameterBagDestroy(dest_parambag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((set_parameter.type == get_parameter.type) && (set_parameter.data_type == get_parameter.data_type) && (set_parameter.data.int_value == get_parameter.data.int_value))
    {
        TEST_PASS("=== PASSED:S1_TC3: SetParameter & GetParameter matches!!!");
    }
    else
    {
        TEST_FAIL("=== FAILED:S1_TC3: SetParameter & GetParameter doesn't match");
    }

    TEST_DBG_FN_EXIT();

}






/*--------------------------------
 *    Device Discovery testcases
 *--------------------------------*/

/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_01,
 * Device Discovery - DeviceDiscovery with valid handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_01()
{
    NAV_OPERATION_HANDLE          discovery_handle;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param = 1;
    NAV_API_STATUS                 start_status, stop_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     80;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Start discovery with all valid parameters */
    start_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", start_status));
    TEST_ASSERT_EQUAL(start_status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);

    /* Stop the discovery */
    stop_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", stop_status));
    TEST_ASSERT_EQUAL(stop_status, NAV_STATUS_OK);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("start_status=%u, stop_status=%u, parambag_status=%u",start_status, stop_status, parambag_status));
    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_ASYNC == start_status) && (NAV_STATUS_OK == stop_status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_01: Testcase PASSED");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_01: Testcase FAILED");
    }


    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_02,
 * Device Discovery - DeviceDiscoveryStart with NULL handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_02()
{
    NAV_OPERATION_HANDLE          discovery_handle;
    PARAMBAG_PARAMETER_BAG        param_bag, no_of_param = 1;
    NAV_API_STATUS                 start_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value    =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     80;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =    5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* Call the discovery API with dicovery_handle as NULL */
    start_status = NAVIGATOR_API_DeviceDiscoveryStart(NULL, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", start_status));
    TEST_ASSERT_EQUAL(start_status, NAV_STATUS_INVALID_PARAMS);

    //start_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, 0, Test_DiscoveryCallback);
    //TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", start_status));
    //TEST_ASSERT_EQUAL(start_status, NAV_STATUS_INVALID_PARAMS);
    //OSTimeDly(500);

    start_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, NULL);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", start_status));
    TEST_ASSERT_EQUAL(start_status, NAV_STATUS_INVALID_PARAMS);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("start_status=%u, parambag_status=%u",start_status, parambag_status));
    /* This condition check is for deciding this testcase PASS or FAIL */
    if(NAV_STATUS_INVALID_PARAMS == start_status)
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_02: NAVIGATOR_API_DeviceDiscoveryStart returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        NAVIGATOR_API_DeviceDiscoveryStop(&discovery_handle);
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_02: NAVIGATOR_API_DeviceDiscoveryStart doesn't return NAV_STATUS_INVALID_PARAMS");
    }


    TEST_DBG_FN_EXIT();
}



/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_03,
 * Device Discovery - DeviceDiscoveryStop with NULL handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_03()
{
    NAV_OPERATION_HANDLE      discovery_handle;
    PARAMBAG_PARAMETER_BAG     param_bag, no_of_param = 1;
    NAV_API_STATUS             status, discovery_stop_status;
    PARAMBAG_API_STATUS        parambag_status;
    PARAMBAG_BAG_PARAMETER     param_devtype;
    PARAMBAG_BAG_PARAMETER     param_serchtarget;
    PARAMBAG_BAG_PARAMETER     param_timeout;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     80;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* API to start the device discovery */
    status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);


    /* API to stop the discovery with discovery_handle = 0 */
    status = NAVIGATOR_API_DeviceDiscoveryStop(0);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status,  NAV_STATUS_INVALID_PARAMS);

    discovery_stop_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, discovery_stop_status:[0x%x]", discovery_stop_status));
    TEST_ASSERT_EQUAL(discovery_stop_status, NAV_STATUS_OK);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("status=%u, parambag_status=%u", status, parambag_status));

    /* This condition check is for deciding this testcase PASS or FAIL */
    if(NAV_STATUS_INVALID_PARAMS == status)
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_03: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_03: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }


    TEST_DBG_FN_EXIT();
}



/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_04,
 * Device Discovery - DeviceDiscovery Stops non-existant discovery
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_04()
{
    NAV_OPERATION_HANDLE      discovery_handle;
    PARAMBAG_PARAMETER_BAG     param_bag, no_of_param = 1;
    NAV_API_STATUS             status;
    PARAMBAG_API_STATUS        parambag_status;
    PARAMBAG_BAG_PARAMETER     param_devtype;
    PARAMBAG_BAG_PARAMETER     param_serchtarget;
    PARAMBAG_BAG_PARAMETER     param_timeout;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     80;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Start the discovery with valid parameters */
    status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);

    /* Stop the discovery with valid discovery_handle */
    status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

    /* Stop the discovery which alredy stoped */
    status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_INVALID_PARAMS);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("status=%u, parambag_status=%u", status, parambag_status));
    /* This condition check is for deciding this testcase PASS or FAIL */
    if(NAV_STATUS_INVALID_PARAMS == status)
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_04: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_04: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }


    TEST_DBG_FN_EXIT();
}



/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_05,
 * Device Discovery - DeviceDiscoveryStart exceeding 3 times
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_05()
{
    NAV_OPERATION_HANDLE      discovery_handle;
    PARAMBAG_PARAMETER_BAG     param_bag, no_of_param = 1;
    NAV_API_STATUS             status, discovery_stop_status;
    PARAMBAG_API_STATUS        parambag_status;
    PARAMBAG_BAG_PARAMETER     param_devtype;
    PARAMBAG_BAG_PARAMETER     param_serchtarget;
    PARAMBAG_BAG_PARAMETER     param_timeout;
    PARAMBAG_ULONG            count, discovery_stop_handle[10];

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     45;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    for(count = 0; count <= 3; count++)    /* Start the discovery with more than 3 times */
    {
        status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
        if(count < 3)
        {
            TEST_DBG_INFO(("\n NAVIGATOR_API_DeviceDiscoveryStart - count=[%d], status=[0x%x]\n", count, status));
            TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
            discovery_stop_handle[count] = discovery_handle;
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\n NAVIGATOR_API_DeviceDiscoveryStart - count=[%d], status=[0x%x]\n", count, status));
            TEST_ASSERT_EQUAL(status, NAV_STATUS_NOT_OK);
        }
    }

    for(count = 0; count < 3; count++)
    {
        /* Stop the discovery */
        discovery_stop_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_stop_handle[count]);
        TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, count=[%u], status:[0x%x]", count, discovery_stop_status));
        TEST_ASSERT_EQUAL(discovery_stop_status, NAV_STATUS_OK);
    }

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("status=%u, discovery_stop_status=%u, parambag_status=%u", status, discovery_stop_status, parambag_status));
    if((NAV_STATUS_NOT_OK == status) && (NAV_STATUS_OK == discovery_stop_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_05: NAVIGATOR_API_DeviceDiscoveryStart returns NAV_STATUS_NOT_OK");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_05: NAVIGATOR_API_DeviceDiscoveryStart doesn't return NAV_STATUS_NOT_OK");
    }


    TEST_DBG_FN_EXIT();
}



/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_06,
 * Device Discovery - DeviceDiscoveryStop exceeding 3 times
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_06()
{
    NAV_OPERATION_HANDLE      discovery_handle;
    PARAMBAG_PARAMETER_BAG     param_bag, no_of_param = 1;
    NAV_API_STATUS             status, discovery_stop_status;
    PARAMBAG_API_STATUS        parambag_status;
    PARAMBAG_BAG_PARAMETER     param_devtype;
    PARAMBAG_BAG_PARAMETER     param_serchtarget;
    PARAMBAG_BAG_PARAMETER     param_timeout;
    PARAMBAG_ULONG            count, discovery_stop_handle[10];

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     45;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    for(count = 0; count < 3; count++)    /* Start the discovery 3 times */
    {
        status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
        TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, count=[%d], status:[0x%x]", count, status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
        discovery_stop_handle[count] = discovery_handle;
        OSTimeDly(1000);
    }

    for(count = 0; count <= 3; count++) /* Stop the discovery more than 3 times */
    {
        /* Stop the discovery */
        discovery_stop_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_stop_handle[count]);
        if (count < 3)
        {
            TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, count=[%d], status:[0x%x]", count, discovery_stop_status));
            TEST_ASSERT_EQUAL(discovery_stop_status, NAV_STATUS_OK);
        }
        else
        {
            TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, count=[%d], status:[0x%x]", count, discovery_stop_status));
            TEST_ASSERT_EQUAL(discovery_stop_status, NAV_STATUS_INVALID_PARAMS);
        }
    }

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("status=%u, discovery_stop_status=%u, parambag_status=%u", status, discovery_stop_status, parambag_status));

    if((NAV_STATUS_ASYNC == status) && (NAV_STATUS_INVALID_PARAMS == discovery_stop_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_06: NAVIGATOR_API_DeviceDiscoveryStart returns PARAMBAG_STATUS_OUT_OF_RESOURCE");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_06: NAVIGATOR_API_DeviceDiscoveryStart doesn't return PARAMBAG_STATUS_OUT_OF_RESOURCE");
    }


    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_07,
 * Device Discovery - GetSessionProperties with valid handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_07()
{
    NAV_OPERATION_HANDLE          discovery_handle;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param     =     1;
    NAV_API_STATUS                 status, properties_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;
    NAV_SESSION_PROPERTY        *session_properties        =    NULL;
    NAV_DEVICE_INFO_REQUEST        *device_info_req        =    NULL;
    NAV_PARTIAL_DEVICE_INFO        *partial_dev_info;// *friendly_name, *device_number;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     40;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Start discovery with all valid parameters */
    status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);

    device_info_req = (NAV_DEVICE_INFO_REQUEST *) APIMalloc(sizeof(NAV_DEVICE_INFO_REQUEST));

    if (device_info_req != NULL)
    {
        device_info_req->device_number         = 2;
        device_info_req->type_of_request     = NAV_DEVICE_INFO_PARTIAL;

        /*Allocating memory to handle only one property(device info)*/
        session_properties = (NAV_SESSION_PROPERTY *) APIMalloc(sizeof(NAV_SESSION_PROPERTY));

        if (session_properties != NULL)
        {
            session_properties->type                         =     NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
            session_properties->data.aggr_data.data         =     (void *)device_info_req;
            session_properties->data.aggr_data.data_len     =     sizeof(NAV_DEVICE_INFO_REQUEST);

            properties_status = NAVIGATOR_API_GetSessionProperties (NAV_SESSION_TYPE_DISCOVERY_SESSION,
                    discovery_handle,
                    session_properties,
                    1,
                    Test_get_sessioncb);

            TEST_DBG_INFO(("NAVIGATOR_API_GetSessionProperties, properties_status:[0x%x]", properties_status));
            TEST_ASSERT_EQUAL(properties_status, NAV_STATUS_OK);

            OSTimeDly(500);
            if(NAV_STATUS_OK == properties_status)
            {

                device_info_req = (NAV_DEVICE_INFO_REQUEST *)(session_properties->data.aggr_data.data);
                TEST_DBG_INFO(("Name of the server=>[%s] \t device number=>[%d]",((NAV_PARTIAL_DEVICE_INFO *)((device_info_req->application_mem).allocated_memory))->friendly_name,((NAV_PARTIAL_DEVICE_INFO *)((device_info_req->application_mem).allocated_memory))->device_number));
                NAV_PORT_free((device_info_req->application_mem).allocated_memory);
            }

            APIFree(session_properties);
        }
        else
        {
            TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_SESSION_PROPERTY"));
        }
        APIFree(device_info_req);
    }
    else
    {
        TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_DEVICE_INFO_REQUEST"));
    }

    /* Stop the discovery */
    status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("properties_status=%u, status=%u, parambag_status=%u", properties_status, status, parambag_status));

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_OK == properties_status) && (NAV_STATUS_OK == status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_07: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_07: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}

#if 0
/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_08,
 * Device Discovery - GetSessionProperties - NULL parameter check
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_08()
{
    NAV_OPERATION_HANDLE          discovery_handle;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param     =     1;
    NAV_API_STATUS                 start_status, status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;
    NAV_SESSION_PROPERTY        *session_properties        =    NULL;
    NAV_DEVICE_INFO_REQUEST        *device_info_req        =    NULL;
    NAV_PARTIAL_DEVICE_INFO        *partial_dev_info;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     40;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Start discovery with all valid parameters */
    start_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x], discovery_handle=[%u]", start_status, discovery_handle));
    TEST_ASSERT_EQUAL(start_status, NAV_STATUS_ASYNC);
    OSTimeDly(7000);

    /* Stop the discovery */
    status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_ASYNC == start_status) && (NAV_STATUS_ASYNC == status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_08: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_08: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}
#endif

/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_08,
 * Device Discovery - GetSessionProperties - NULL parameter check
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_08()
{
    NAV_OPERATION_HANDLE          discovery_handle;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param     =     1;
    NAV_API_STATUS                 status, properties_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;
    NAV_SESSION_PROPERTY        *session_properties        =    NULL;
    NAV_DEVICE_INFO_REQUEST        *device_info_req        =    NULL;
    NAV_PARTIAL_DEVICE_INFO        *partial_dev_info;//, *friendly_name, *device_number;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     40;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Start discovery with all valid parameters */
    status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);

    device_info_req = (NAV_DEVICE_INFO_REQUEST *) APIMalloc(sizeof(NAV_DEVICE_INFO_REQUEST));

    if (device_info_req != NULL)
    {
        device_info_req->device_number         = 4;
        device_info_req->type_of_request     = NAV_DEVICE_INFO_PARTIAL;

        /*Allocating memory to handle only one property(device info)*/
        session_properties = (NAV_SESSION_PROPERTY *) APIMalloc(sizeof(NAV_SESSION_PROPERTY));

        if (session_properties != NULL)
        {
            session_properties->type                     =     NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
            session_properties->data.aggr_data.data     =     (void *)device_info_req;
            session_properties->data.aggr_data.data_len =     sizeof(NAV_DEVICE_INFO_REQUEST);

            properties_status = NAVIGATOR_API_GetSessionProperties (NAV_SESSION_TYPE_DISCOVERY_SESSION,
                    discovery_handle,
                    NULL,
                    1,
                    Test_get_sessioncb);

            TEST_DBG_INFO(("NAVIGATOR_API_GetSessionProperties, properties_status:[0x%x]", properties_status));
            TEST_ASSERT_EQUAL(properties_status, NAV_STATUS_INVALID_PARAMS);

            OSTimeDly(500);

            APIFree(session_properties);
        }
        else
        {
            TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_SESSION_PROPERTY"));
        }
        APIFree(device_info_req);
    }
    else
    {
        TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_DEVICE_INFO_REQUEST"));
    }



    /* Stop the discovery */
    status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("properties_status=%u, status=%u, parambag_status=%u", properties_status, status, parambag_status));

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_INVALID_PARAMS== properties_status) && (NAV_STATUS_OK == status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_07: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_07: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_09,
 * Device Discovery - GetSessionProperties - Invalid session type
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_09()
{
    NAV_OPERATION_HANDLE          discovery_handle;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param     =     1;
    NAV_API_STATUS                 status, properties_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;
    NAV_SESSION_PROPERTY        *session_properties        =    NULL;
    NAV_DEVICE_INFO_REQUEST        *device_info_req        =    NULL;
    NAV_PARTIAL_DEVICE_INFO        *partial_dev_info;// *friendly_name, *device_number;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     40;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Start discovery with all valid parameters */
    status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);

    device_info_req = (NAV_DEVICE_INFO_REQUEST *) APIMalloc(sizeof(NAV_DEVICE_INFO_REQUEST));

    if (device_info_req != NULL)
    {
        device_info_req->device_number         = 2;
        device_info_req->type_of_request     = NAV_DEVICE_INFO_PARTIAL;

        /*Allocating memory to handle only one property(device info)*/
        session_properties = (NAV_SESSION_PROPERTY *) APIMalloc(sizeof(NAV_SESSION_PROPERTY));

        if (session_properties != NULL)
        {
            session_properties->type = NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
            session_properties->data.aggr_data.data = (void *)device_info_req;
            session_properties->data.aggr_data.data_len = sizeof(NAV_DEVICE_INFO_REQUEST);

            properties_status = NAVIGATOR_API_GetSessionProperties (50,
                    discovery_handle,
                    session_properties,
                    1,
                    Test_get_sessioncb);

            TEST_DBG_INFO(("NAVIGATOR_API_GetSessionProperties, properties_status:[0x%x]", properties_status));
            TEST_ASSERT_EQUAL(properties_status, NAV_STATUS_INVALID_PARAMS);

            OSTimeDly(500);

            APIFree(session_properties);
        }
        else
        {
            TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_SESSION_PROPERTY"));
        }
        APIFree(device_info_req);
    }
    else
    {
        TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_DEVICE_INFO_REQUEST"));
    }



    /* Stop the discovery */
    status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("properties_status=%u, status=%u, parambag_status=%u", properties_status, status, parambag_status));

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_INVALID_PARAMS == properties_status) && (NAV_STATUS_OK == status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_07: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_07: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}


/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_10,
 * Device Discovery - GetSessionProperties for invalid handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_10()
{
    NAV_OPERATION_HANDLE          discovery_handle;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param     =     1;
    NAV_API_STATUS                 status, properties_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;
    NAV_SESSION_PROPERTY        *session_properties        =    NULL;
    NAV_DEVICE_INFO_REQUEST        *device_info_req        =    NULL;
    NAV_PARTIAL_DEVICE_INFO        *partial_dev_info;// *friendly_name, *device_number;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     40;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* Start discovery with all valid parameters */
    status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
    OSTimeDly(1000);

    /* Stop the discovery */
    status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
    TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
    TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


    device_info_req = (NAV_DEVICE_INFO_REQUEST *) APIMalloc(sizeof(NAV_DEVICE_INFO_REQUEST));

    if (device_info_req != NULL)
    {
        device_info_req->device_number         = 2;
        device_info_req->type_of_request     = NAV_DEVICE_INFO_PARTIAL;

        /* Allocating memory to handle only one property(device info)*/
        session_properties = (NAV_SESSION_PROPERTY *) APIMalloc(sizeof(NAV_SESSION_PROPERTY));

        if (session_properties != NULL)
        {
            session_properties->type                         =     NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
            session_properties->data.aggr_data.data         =     (void *)device_info_req;
            session_properties->data.aggr_data.data_len     =     sizeof(NAV_DEVICE_INFO_REQUEST);

            printf("\n Reached upto GetSessionProperties \n");

            properties_status = NAVIGATOR_API_GetSessionProperties (NAV_SESSION_TYPE_DISCOVERY_SESSION,
                    discovery_handle,
                    session_properties,
                    1,
                    Test_get_sessioncb);

            TEST_DBG_INFO(("NAVIGATOR_API_GetSessionProperties, properties_status:[0x%x]", properties_status));
            TEST_ASSERT_EQUAL(properties_status, NAV_STATUS_INVALID_PARAMS);

            APIFree(session_properties);
        }
        else
        {
            TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_SESSION_PROPERTY"));
        }
        APIFree(device_info_req);
    }
    else
    {
        TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_DEVICE_INFO_REQUEST"));
    }

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("properties_status=%u, status=%u, parambag_status=%u", properties_status, status, parambag_status));

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_INVALID_PARAMS == properties_status) && (NAV_STATUS_OK == status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_10: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_10: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}


#if 0
/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_11,
 * Device Discovery - DeviceDiscovery with valid handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_11()
{
    NAV_OPERATION_HANDLE          discovery_handle, count=0;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param = 1;
    NAV_API_STATUS                 start_status, stop_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     80;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    for(count = 0; count < 15; count++)
    {

        /* Start discovery with all valid parameters */
        start_status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
        TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x], count=%d", start_status, count));
        TEST_ASSERT_EQUAL(start_status, NAV_STATUS_ASYNC);
        OSTimeDly(1000);

        /* Stop the discovery */
        stop_status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", stop_status));
        TEST_ASSERT_EQUAL(stop_status, NAV_STATUS_ASYNC);
        OSTimeDly(1000);
    }

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_ASYNC == start_status) && (NAV_STATUS_ASYNC == stop_status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_11: Testcase PASSED");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_11: Testcase FAILED");
    }


    TEST_DBG_FN_EXIT();
}

#endif


/*------------------------------------------------------------------------------------
 * Suite1_Discovery_TestCase_11,
 * Device Discovery - GetSessionProperties with valid handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Discovery_TestCase_11()
{
    NAV_OPERATION_HANDLE          discovery_handle, count = 0;
    PARAMBAG_PARAMETER_BAG         param_bag, no_of_param     =     1;
    NAV_API_STATUS                 status, properties_status;
    PARAMBAG_API_STATUS            parambag_status;
    PARAMBAG_BAG_PARAMETER         param_devtype;
    PARAMBAG_BAG_PARAMETER         param_serchtarget;
    PARAMBAG_BAG_PARAMETER         param_timeout;
    NAV_SESSION_PROPERTY        *session_properties        =    NULL;
    NAV_DEVICE_INFO_REQUEST        *device_info_req        =    NULL;
    NAV_PARTIAL_DEVICE_INFO        *partial_dev_info;// *friendly_name, *device_number;

    TEST_DBG_FN_ENTRY();

    /* API to create a parameter bag */
    parambag_status =  PARAMBAG_API_Create(&param_bag);
    TEST_DBG_INFO(("PARAMBAG_API_Create, status:[0x%x], param_bag=[%u]", parambag_status, param_bag));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    /* add the device type */
    param_devtype.type                 =     NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
    param_devtype.data_type         =     PARAMBAG_PARAM_DATATYPE_INT;
    param_devtype.data.int_value     =     DLNA_DMS;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_devtype, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the search target */
    param_serchtarget.type                             =     NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
    param_serchtarget.data_type                     =     PARAMBAG_PARAM_DATATYPE_STRING;
    param_serchtarget.data.string_data.string         =     "urn:schemas-upnp-org:device:MediaServer:1";
    param_serchtarget.data.string_data.string_len     =     40;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_serchtarget, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);


    /* add the timeout value */
    param_timeout.type                 =     NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
    param_timeout.data_type            =     PARAMBAG_PARAM_DATATYPE_INT;
    param_timeout.data.int_value     =     5;

    parambag_status = PARAMBAG_API_SetParameter(param_bag, &param_timeout, no_of_param);
    TEST_DBG_INFO(("PARAMBAG_API_SetParameter, status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    for(count = 0;count < 15; count++)
    {
        /* Start discovery with all valid parameters */
        status = NAVIGATOR_API_DeviceDiscoveryStart(&discovery_handle, param_bag, Test_DiscoveryCallback);
        TEST_DBG_INFO(("\n\n count=%u ******** discovery_handle=%u ************",count, discovery_handle));
        TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStart, status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
        OSTimeDly(1000);

        device_info_req = (NAV_DEVICE_INFO_REQUEST *) APIMalloc(sizeof(NAV_DEVICE_INFO_REQUEST));

        if (device_info_req != NULL)
        {
            device_info_req->device_number         = 2;
            device_info_req->type_of_request     = NAV_DEVICE_INFO_PARTIAL;

            /*Allocating memory to handle only one property(device info)*/
            session_properties = (NAV_SESSION_PROPERTY *) APIMalloc(sizeof(NAV_SESSION_PROPERTY));

            if (session_properties != NULL)
            {
                session_properties->type                         =     NAV_SESSION_PROPERTY_DISCOVERY_DEVICE_INFO_REQUEST;
                session_properties->data.aggr_data.data         =     (void *)device_info_req;
                session_properties->data.aggr_data.data_len     =     sizeof(NAV_DEVICE_INFO_REQUEST);

                properties_status = NAVIGATOR_API_GetSessionProperties (NAV_SESSION_TYPE_DISCOVERY_SESSION,
                        discovery_handle,
                        session_properties,
                        1,
                        Test_get_sessioncb);

                TEST_DBG_INFO(("NAVIGATOR_API_GetSessionProperties, properties_status:[0x%x]", properties_status));
                TEST_ASSERT_EQUAL(properties_status, NAV_STATUS_OK);

                OSTimeDly(500);

                device_info_req = (NAV_DEVICE_INFO_REQUEST *)(session_properties->data.aggr_data.data);
                TEST_DBG_INFO(("Name of the server=>[%s] \t device number=>[%d]",((NAV_PARTIAL_DEVICE_INFO *)((device_info_req->application_mem).allocated_memory))->friendly_name,((NAV_PARTIAL_DEVICE_INFO *)((device_info_req->application_mem).allocated_memory))->device_number));
                NAV_PORT_free((device_info_req->application_mem).allocated_memory);

                APIFree(session_properties);
            }
            else
            {
                TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_SESSION_PROPERTY"));
            }
            APIFree(device_info_req);
        }
        else
        {
            TEST_DBG_INFO(("RequestDeviceInfo: Failed Memory allocation for NAV_DEVICE_INFO_REQUEST"));
        }

        /* Stop the discovery */
        status = NAVIGATOR_API_DeviceDiscoveryStop(discovery_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_DeviceDiscoveryStop, status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);
        OSTimeDly(1000);
    }

    parambag_status = PARAMBAG_API_ParameterBagDestroy(param_bag);
    TEST_DBG_INFO(("parambag_destroy_status:[0x%x]", parambag_status));
    TEST_ASSERT_EQUAL(parambag_status, PARAMBAG_STATUS_OK);

    TEST_DBG_INFO(("properties_status=%u, status=%u, parambag_status=%u", properties_status, status, parambag_status));

    /* This condition check is for deciding this testcase PASS or FAIL */
    if((NAV_STATUS_ASYNC == properties_status) && (NAV_STATUS_OK == status) && (PARAMBAG_STATUS_OK == parambag_status))
    {
        TEST_PASS("=== PASSED:Suite1_Discovery_TestCase_11: NAVIGATOR_API_DeviceDiscoveryStop returns NAV_STATUS_INVALID_PARAMS");
    }
    else
    {
        TEST_FAIL("=== FAILED:Suite1_Discovery_TestCase_11: NAVIGATOR_API_DeviceDiscoveryStop doesn't return NAV_STATUS_INVALID_PARAMS");
    }

    TEST_DBG_FN_EXIT();
}


#if 1
/***************************************** BROWSE Testing *************************************************************/

/*--------------------------------
 *    Browsing testcases
 *--------------------------------*/

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_01,
 * Browsing - Valid Input parameters (in ParamBag, Browse Request, Session Handle)
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_01()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator(" Navigator Browser Component Testing - Starts ");

    disp_line_seperator("Suite1_Browsing_TestCase_01() - Valid Input parameters");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *) "http://10.201.77.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[%d]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_02,
 * Browsing - BrowseCreateSession - NULL parameter check
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_02()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;

    disp_line_seperator("Suite1_Browsing_TestCase_02() - BrowseCreateSession - NULL parameter check");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        /* Session Handle is NULL */
        status = NAVIGATOR_API_BrowseCreateSession(NULL, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_INVALID_PARAMS == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_02:(Session Handle is NULL) NAVIGATOR_API_BrowseCreateSession returns NAV_STATUS_INVALID_PARAMS");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_02: (Session Handle is NULL) NAVIGATOR_API_BrowseCreateSession doesn't return NAV_STATUS_INVALID_PARAMS");
        }

        /* Application's callback function is NULL */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, NULL);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_INVALID_PARAMS == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_02:(Application's Callback Function is NULL) NAVIGATOR_API_BrowseCreateSession returns NAV_STATUS_INVALID_PARAMS");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_02: (Application's Callback Function is NULL) NAVIGATOR_API_BrowseCreateSession doesn't return NAV_STATUS_INVALID_PARAMS");
        }
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_03,
 * Browsing - NAVIGATOR_API_Browse - NULL parameter check
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_03()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_03() - NAVIGATOR_API_Browse - NULL parameter check");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        /* Session Handle is NULL */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, NULL, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): status:[0x%x]", status));
            if(NAV_STATUS_INVALID_PARAMS == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_03: NAVIGATOR_API_Browse() returns NAV_STATUS_INVALID_PARAMS");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_03: NAVIGATOR_API_Browse() does not return NAV_STATUS_INVALID_PARAMS");
            }
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}



/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_04,
 * Browsing - NAVIGATOR_API_BrowseDestroySession - invalid Session handle
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_04()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;

    disp_line_seperator("Suite1_Browsing_TestCase_04() - NAVIGATOR_API_BrowseDestroySession - invalid Session handle");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: Session Destroy 1st attempt: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    


        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: Session Destroy 2nd attempt: status:[0x%x]", status));
        if(NAV_STATUS_INVALID_PARAMS == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_04: NAVIGATOR_API_BrowseDestroySession() returns NAV_STATUS_INVALID_PARAMS");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_04: NAVIGATOR_API_BrowseDestroySession() does not return NAV_STATUS_INVALID_PARAMS");
        }

    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }
}



/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_05,
 * Browsing - Incomplete Browse request params
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_05()
{
    NAV_API_STATUS                 status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG         param_bag;
    PARAMBAG_BAG_PARAMETER         pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA     *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE          session_handle;
    NAV_BrowseCallBackFn         BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST             p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_05() - Incomplete Browse request params");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
#if 1
        disp_subline_seperator();
        TEST_DBG_INFO(("1. Browser: Improper Object ID...."));
        p_browse_request.object_id       =     (NAV_UBYTE *)"a";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
                TEST_DBG_INFO(("Navigator Component does not parse Object ID given from Application..."));
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));
            break;
        }

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
        }
#endif
#if 1
        disp_subline_seperator();
        TEST_DBG_INFO(("2. Browser: Starting Index is non-zero(3) ...."));
        p_browse_request.object_id         =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag       =     0;
        p_browse_request.starting_index    =     3;
        p_browse_request.requested_count   =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("Browser: Navigator Test: Before BROWSE: session_handle: %ld", session_handle));
            TEST_DBG_INFO(("Object ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);

            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%d]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));
            break;
        }

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
        }
#endif
#if 1       
        disp_subline_seperator();

        TEST_DBG_INFO(("3. Browser: Request count is Zero...."));
        p_browse_request.object_id          =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag        =     0;
        p_browse_request.starting_index     =     0;
        p_browse_request.requested_count    =     0;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * 8);

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("\r\nBrowser: Navigator Test: Before BROWSE: session_handle: %lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("Browser: Failed to allocate dynamic memory for Browsing..."));
            break;
        }

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
        }
#endif
#if 1
        disp_subline_seperator();
        TEST_DBG_INFO(("4. Browser: application's memory for response is NULL...."));
        p_browse_request.object_id         =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag       =     0;
        p_browse_request.starting_index    =     0;
        p_browse_request.requested_count   =     8;

        p_browse_request.application_mem.allocated_memory = NULL;

        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("Browser: Navigator Test: Before BROWSE: session_handle: %lx", session_handle));
        TEST_DBG_INFO(("Object ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));        
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            TEST_DBG_INFO(("\r\nError status will be updated to Application's callback function from Navigator component"));
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
#endif
#if 1
        disp_subline_seperator();
        TEST_DBG_INFO(("5. Browser: Application memory to store response is less than request count...."));
        p_browse_request.object_id         =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag       =     0;
        p_browse_request.starting_index    =     0;
        p_browse_request.requested_count   =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * 4);;

        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * 4);

        TEST_DBG_INFO(("Browser: Navigator Test: Before BROWSE: session_handle: %lx", session_handle));
        TEST_DBG_INFO(("Object ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            TEST_DBG_INFO(("Navigator Component Thread will update error response to application through callback..."));
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
        }
#endif
#if 1
        disp_subline_seperator();
        TEST_DBG_INFO(("6. Browser: Param Bag ID of Browse request is zero...."));
        p_browse_request.object_id         =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag       =     0;
        p_browse_request.starting_index    =     0;
        p_browse_request.requested_count   =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);;

        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("Browser: Navigator Test: Before BROWSE: session_handle: %lx", session_handle));
        TEST_DBG_INFO(("Object ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, 0, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            TEST_DBG_INFO(("Navigator uses ParamBag values supplied during Browse session creation..."));
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_05: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);

        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
        }
#endif

        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

}

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_06,
 * Browsing - Incorrect ParamBag Values - Sort Type is NAV_SORT_NONE
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_06()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_06() - Incorrect ParamBag Values - Sort Type is NAV_SORT_NONE");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_NONE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_06: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
                TEST_DBG_INFO(("Error status will be updated directly by Navigator component to application..."));
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_06: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_07,
 * Browsing - Param Bag Values - Sort Type Is Descending
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_07()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_07() -  Param Bag Values - Sort Type Is Descending");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_DESCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_07: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_07: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_08,
 * Browsing - Incomplete ParamBag Values - accept-language is non english 'en'
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_08()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_08()- Incomplete ParamBag Values: accept-language is non english 'en'");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_DESCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"fr";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("fr");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_08: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_08: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_09,
 * Browsing - Incorrect ParamBag Values - Unsupported Device Type is configured
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_09()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_09()- Incorrect ParamBag Values - Unsupported Device Type is configured");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_DESCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =    (PARAMBAG_UBYTE *) "en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMR;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_NOT_OK == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_09: NAVIGATOR_API_Browse() returns NAV_STATUS_NOT_OK");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_09: NAVIGATOR_API_Browse() does not return NAV_STATUS_NOT_OK");
            }
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_10,
 * Browsing - Incomplete ParamBag - Sort Criteria is Not Set
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_10()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_10()- Incomplete ParamBag - Sort Criteria is Not Set");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria is not set..."));

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_10: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
                TEST_DBG_INFO(("Error response is updated to Application directly through callback..."));
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_10: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_11,
 * Browsing - Incomplete ParamBag - Control-URL is Not Set
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_11()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_11()- Incomplete ParamBag - Control-URL is Not Set");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        TEST_DBG_INFO(("Control-URL value is not set in ParamBag"));

        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_11: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
                TEST_DBG_INFO(("Error response is updated to Application directly through callback..."));
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_11: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_12,
 * Browsing - Incomplete ParamBag - Accept-Language is Not Set
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_12()

{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_12()- Incomplete ParamBag - Accept-Language is Not Set");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language is not Set <Param Bag ID:%x>", param_bag));


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_12: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
                TEST_DBG_INFO(("Error response is updated to Application directly through callback..."));
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_12: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_13,
 * Browsing - Incomplete ParamBag - Device Type is not set
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_13()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_13()- Incomplete ParamBag - Device Type is not set");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type is Not Set"));

        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =     (NAV_UBYTE *)"0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_NOT_OK == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_13: NAVIGATOR_API_Browse() returns NAV_STATUS_NOT_OK");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_13: NAVIGATOR_API_Browse() does not return NAV_STATUS_NOT_OK");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_14,
 * Browsing - Browse Operation without Creating session
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_14()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle = 999;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_14() - Browse Operation without Creating session");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */        
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): Browse Session is not created...\r\n"));

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "0";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            if(NAV_STATUS_INVALID_PARAMS == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_14: NAVIGATOR_API_Browse() returns NAV_STATUS_INVALID_PARAMS");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_14: NAVIGATOR_API_Browse() does not return NAV_STATUS_INVALID_PARAMS");
            }
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

#if 0
/*------------------------------------------------------------------------------------
 * Suite1_SetParam_TestCase_1,
 * Browsing - Browse Operation without Creating session
 *------------------------------------------------------------------------------------
 */
void Suite1_SetParam_TestCase_1()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   param_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle = 999;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_SetParam_TestCase_1() - LVP setparam ");

    printf("iNSDIE Suite1_SetParam_TestCase_1\n");  

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        NAV_PARAM_TYPE_STRING_DEVICE_ID,
        ,
        

        /* Update Control URL */
       pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_SET_LVP_AT_SERVER ;
       pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
       
       status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
       TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
       TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Control URL */
        pb_parameter_arr_set[1].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[1].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[1].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.77.240:42200/upnp/control/content_directory";
        pb_parameter_arr_set[1].data.string_data.string_len =     strlen("http://10.201.77.240:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[2].type         =     NAV_PARAM_TYPE_STRING_DEVICE_ID;
        pb_parameter_arr_set[2].data_type    =     PARAMBAG_PARAM_DATATYPE_STRING;        
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"0/3/424/428";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("0/3/424/428");


        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_INT_LVP;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     120;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Initializations */
        BrCallBackFunc = NAV_SOAP_SetLVPCallBack; /*Assign Browse response callback function */

        /* Create Browse session */        
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): Browse Session is not created...\r\n"));
    

        status = NAVIGATOR_API_SetParameter(0,0, param_bag, BrCallBackFunc, 1);

        TEST_DBG_INFO(("NAVIGATOR_API_SetParameter(): New SetParameter Session: status:[0x%x]", status));
        if(NAV_STATUS_INVALID_PARAMS == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_14: NAVIGATOR_API_Browse() returns NAV_STATUS_INVALID_PARAMS");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_14: NAVIGATOR_API_Browse() does not return NAV_STATUS_INVALID_PARAMS");
        }
        OSTimeDly(1000);
 
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

#endif

/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_15,
 * Browsing - Different Browse Operation Scenarios
 *------------------------------------------------------------------------------------
 */

PARAMBAG_PARAMETER_BAG         param_bag;

static void Browse_RootContainer_MetaData(NAV_OPERATION_HANDLE  session_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_RootContainer_MetaData");

    p_browse_request.object_id = (NAV_UBYTE *)"0";     
    p_browse_request.browse_flag = 1; /* MetaData */
    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

static void Browse_RootContainer_SubContainers(NAV_OPERATION_HANDLE  session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_RootContainer_SubContainers");

    p_browse_request.object_id = (NAV_UBYTE *)"0";     

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

static void Browse_NthContainer_MetaData(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_MetaData");

    p_browse_request.object_id = (NAV_UBYTE *)"0/1/9/15/310/311/312";     

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

static void Browse_NthContainer_AudioItemList(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_AudioItemList");

    p_browse_request.object_id = (NAV_UBYTE *)"0/1/32";     

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


static void Browse_NthContainer_VideoItemList(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_VideoItemList");

    p_browse_request.object_id = (NAV_UBYTE *)"0/3/466";     

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

static void Browse_AudioItem_MetaData(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_AudioItem_MetaData");

    p_browse_request.object_id =(NAV_UBYTE *) "0/1/9/14/3419/3417";     

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


static void Browse_NthContainer_ImageItemList(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_NthContainer_ImageItemList");

    p_browse_request.object_id = (NAV_UBYTE *)"0/2/20/21";     

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}    

static void Browse_VideoItem_MetaData(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_VideoItem_MetaData");

    p_browse_request.object_id = (NAV_UBYTE *)"0/3/25/29/468/4090";     

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


static void Browse_ImageItem_MetaData(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_ImageItem_MetaData");

    p_browse_request.object_id = (NAV_UBYTE *)"0/2/20/23/474/552";     

    //p_browse_request.browse_flag = 0; /* Direct Children */
    p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


static void Browse_AnyItems_SubContainer(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_AnyItems_SubContainer");

    p_browse_request.object_id = (NAV_UBYTE *)"0/3/25/29/468/465";     

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

static void Browse_EmptyContainer_ItemList(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_EmptyContainer_ItemList");

    p_browse_request.object_id = (NAV_UBYTE *)"0/5/6";     

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}

static void Browse_StorageContainer_ItemList(NAV_OPERATION_HANDLE session_handle)
{    
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST p_browse_request;

    disp_line_seperator("Browse_StorageContainer_ItemList");

    p_browse_request.object_id = (NAV_UBYTE *)"0/4/115";     

    p_browse_request.browse_flag = 0; /* Direct Children */
    //p_browse_request.browse_flag = 1; /* MetaData */

    p_browse_request.starting_index = 0;
    p_browse_request.requested_count = 8; /* Do not set to 0 */

    strcpy((char *)p_browse_request.browse_filter, "*");

    p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

        TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
        TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                    p_browse_request.object_id, p_browse_request.requested_count,
                    p_browse_request.starting_index,
                    p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                    p_browse_request.application_mem.allocate_size));

        status = NAVIGATOR_API_Browse(session_handle, param_bag, &p_browse_request, 0);
        TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_ASYNC == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_15: NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
        }
        OSTimeDly(1000);
    }
    else
    {
        TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_15,
 * Browsing - - Different Browse Scenarios 
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_15()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;

    disp_line_seperator("Suite1_Browsing_TestCase_15() - Different Browse Scenarios ");

    do
    {
        status = PARAMBAG_API_Create(&param_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(param_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, param_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        Browse_RootContainer_MetaData(session_handle); /* First Browse request */

        Browse_RootContainer_SubContainers(session_handle);    /* First Level Container Access */

        Browse_NthContainer_MetaData(session_handle);        

        Browse_NthContainer_AudioItemList(session_handle);

        Browse_NthContainer_VideoItemList(session_handle);

        Browse_NthContainer_ImageItemList(session_handle);

        Browse_AudioItem_MetaData(session_handle);

        Browse_VideoItem_MetaData(session_handle);

        Browse_ImageItem_MetaData(session_handle);

        Browse_AnyItems_SubContainer(session_handle);

        Browse_EmptyContainer_ItemList(session_handle);

        Browse_StorageContainer_ItemList(session_handle);

        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }
}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_16,
 * Browsing - Reach Max Browse session create limit 
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_16()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   lparam_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle[10];
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_16() - Reach Max Browse session create limit ");

    do
    {
        status = PARAMBAG_API_Create(&lparam_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[0]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): <Attempt 1> New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[1]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): <Attempt 2> New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[2]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): <Attempt 3> New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[3]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): <Attempt 4> New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[4]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): <Attempt 5> New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[5]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[6]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[7]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        status = NAVIGATOR_API_BrowseCreateSession(&(session_handle[8]), lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        if(NAV_STATUS_NOT_OK == status)
        {
            TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_16: NAVIGATOR_API_Browse() returns NAV_STATUS_NOT_OK");
        }
        else
        {
            TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_16: NAVIGATOR_API_Browse() does not return NAV_STATUS_NOT_OK");
        }        

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "0/4/608/621";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle[0]));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            status = NAVIGATOR_API_Browse(session_handle[0], lparam_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): New Browse Session: status:[0x%x]", status));
            TEST_ASSERT_EQUAL(status, NAV_STATUS_ASYNC);
            OSTimeDly(1000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[0]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    


        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[1]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    


        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[2]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    


        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[3]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[4]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[5]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[6]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle[7]);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    

    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}


/*------------------------------------------------------------------------------------
 * Suite1_Browsing_TestCase_17,
 * Browsing - Reach Max Simultaneous Browse sessions limit 
 *------------------------------------------------------------------------------------
 */
void Suite1_Browsing_TestCase_17()
{
    NAV_API_STATUS           status    =    NAV_STATUS_ASYNC;
    PARAMBAG_PARAMETER_BAG   lparam_bag;
    PARAMBAG_BAG_PARAMETER   pb_parameter_arr_set[4];
    NAV_PARAM_SORT_CRITERIA  *sort_criteria     =     NULL;
    NAV_OPERATION_HANDLE     session_handle;
    NAV_BrowseCallBackFn     BrCallBackFunc     =     NULL;
    NAV_BROWSE_REQUEST       p_browse_request;

    disp_line_seperator("Suite1_Browsing_TestCase_17() - Reach Max Simultaneous Browse sessions limit");

    do
    {
        status = PARAMBAG_API_Create(&lparam_bag);
        TEST_DBG_INFO(("PARAMBAG_API_Create: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Control URL */
        pb_parameter_arr_set[0].type                        =     NAV_PARAM_TYPE_BROWSE_SEARCH_CONTROL_URL ;
        pb_parameter_arr_set[0].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING ;
        pb_parameter_arr_set[0].data.string_data.string     =     (PARAMBAG_UBYTE *)"http://10.201.79.88:42200/upnp/control/content_directory";
        pb_parameter_arr_set[0].data.string_data.string_len =     strlen("http://10.201.79.88:42200/upnp/control/content_directory");

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[0], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Control-URL: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Sort Criteria */
        pb_parameter_arr_set[1].type         =     NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        pb_parameter_arr_set[1].data_type    =     PARAMBAG_PARAM_DATATYPE_AGGREGATE;

        sort_criteria = (NAV_PARAM_SORT_CRITERIA  *) NAV_PORT_malloc(sizeof(NAV_PARAM_SORT_CRITERIA));
        if(NULL == sort_criteria)
        {
            TEST_DBG_INFO(("Failed to allocated run-time memory...")); 
            break;
        }
        sort_criteria->sort_order           =     NAV_SORT_ASCENDING;
        sort_criteria->type_of_sort         =     NAV_SORT_TITLE;

        pb_parameter_arr_set[1].data.aggr_data.data     = (void *) sort_criteria;
        pb_parameter_arr_set[1].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[1], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Sort-Criteria: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Update Accept Language */
        pb_parameter_arr_set[2].type                        =     NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        pb_parameter_arr_set[2].data_type                   =     PARAMBAG_PARAM_DATATYPE_STRING;
        pb_parameter_arr_set[2].data.string_data.string     =     (PARAMBAG_UBYTE *)"en";
        pb_parameter_arr_set[2].data.string_data.string_len =     strlen("en");

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[2], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: Accept-Language: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Update Device Type */
        pb_parameter_arr_set[3].type             =     NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        pb_parameter_arr_set[3].data_type        =     PARAMBAG_PARAM_DATATYPE_INT;
        pb_parameter_arr_set[3].data.int_value   =     DLNA_DMP;

        status = PARAMBAG_API_SetParameter(lparam_bag, &pb_parameter_arr_set[3], 1);
        TEST_DBG_INFO(("PARAMBAG_API_SetParameter: DLNA-Device Type: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);


        /* Initializations */
        BrCallBackFunc = Test_BrowserCallBack; /* Assign Browse response callback function */

        /* Create Browse session */
        status = NAVIGATOR_API_BrowseCreateSession(&session_handle, lparam_bag, BrCallBackFunc);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseCreateSession(): New Browse Session: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);

        /* Browse operation */
        p_browse_request.object_id       =    (NAV_UBYTE *) "21";
        p_browse_request.browse_flag     =     0;
        p_browse_request.starting_index  =     0;
        p_browse_request.requested_count =     8;

        p_browse_request.application_mem.allocated_memory = NAV_PORT_malloc(sizeof(NAV_OBJECT) * p_browse_request.requested_count);
        if(NULL != p_browse_request.application_mem.allocated_memory)
        {
            p_browse_request.application_mem.allocate_size = (sizeof(NAV_OBJECT) * p_browse_request.requested_count);

            TEST_DBG_INFO(("CUNIT Test Stub: Before BROWSE: session_handle: 0x%lx", session_handle));
            TEST_DBG_INFO(("\r\nObject ID:%s - Req Count:%d - start index:%d - browser flag:%d - alloc mem ptr:%p - alloc size:%ld",
                        p_browse_request.object_id, p_browse_request.requested_count,
                        p_browse_request.starting_index,
                        p_browse_request.browse_flag, p_browse_request.application_mem.allocated_memory,
                        p_browse_request.application_mem.allocate_size));

            /* Attempt 1 */
            status = NAVIGATOR_API_Browse(session_handle, lparam_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): Browse Session 1: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_17: <Attempt 1> NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_17: <Attempt 1> NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }

            /* Attempt 2 */
            status = NAVIGATOR_API_Browse(session_handle, lparam_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): Browse Session 2: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_17: <Attempt 2> NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_17: <Attempt 2> NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }

            /* Attempt 3 */
            status = NAVIGATOR_API_Browse(session_handle, lparam_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): Browse Session 3: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_17: <Attempt 3> NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_17: <Attempt 3> NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }

            /* Attempt 4 */
            status = NAVIGATOR_API_Browse(session_handle, lparam_bag, &p_browse_request, 0);
            TEST_DBG_INFO(("NAVIGATOR_API_Browse(): Browse Session 4: status:[0x%x]", status));
            if(NAV_STATUS_ASYNC == status)
            {
                TEST_PASS("=== PASSED: Suite1_Browsing_TestCase_17: <Attempt 4> NAVIGATOR_API_Browse() returns NAV_STATUS_ASYNC");

                TEST_DBG_INFO(("Error status will be updated directly by Navigator component to application\r\n"));
            }
            else
            {
                TEST_FAIL("=== FAILED: Suite1_Browsing_TestCase_17: <Attempt 4> NAVIGATOR_API_Browse() does not return NAV_STATUS_ASYNC");
            }

            OSTimeDly(4000);
        }
        else
        {
            TEST_DBG_INFO(("\r\nBrowser: Failed to allocate dynamic memory for Browsing..."));            
            break;
        }

        /* Destroy Browse session */
        status = NAVIGATOR_API_BrowseDestroySession(session_handle);
        TEST_DBG_INFO(("NAVIGATOR_API_BrowseDestroySession: status:[0x%x]", status));
        TEST_ASSERT_EQUAL(status, NAV_STATUS_OK);    
    }while(NAV_FALSE);

    if(NULL != sort_criteria)
    {
        NAV_PORT_free(sort_criteria);
    }

    if(NULL != p_browse_request.application_mem.allocated_memory)
    {
        NAV_PORT_free(p_browse_request.application_mem.allocated_memory);
    }
}




#endif
