#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* API includes */
#include "apippm.h"

#include "Basic.h"

#define VALIDATE_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE != (hndl))

static PPM_API_CLIENT_HANDLE g_client_handle = PPM_API_INVALID_HANDLE;

static PPM_API_REQUEST_HANDLE g_execution_response_bookmark_local_request_handle =
    PPM_API_INVALID_HANDLE;

static UBYTE g_bookmark_identifier[64] = {0};

static PPM_API_RESPONSE_EXTRA_INFO g_execution_response_bookmark_local_extra_info = {0};

static PPM_API_STATUS
execution_response_bookmark_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_tbr_check_dest_identifier(PPM_API_REQUEST_HANDLE request_handle,
                                                  void *user_tag,
                                                  PPM_API_STATUS status,
                                                  PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_series_local_invalid_status_clbk(
                                            PPM_API_REQUEST_HANDLE request_handle,
                                            void *user_tag,
                                            PPM_API_STATUS status,
                                            PPM_API_RESPONSE_EXTRA_INFO *extra_info);

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_ppm_test_bookmark_suit(void)
{
    int retVal = 0;
    PPM_Init();
    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("PPM_TEST_BOOKMARK", &g_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_ppm_test_bookmark_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(g_client_handle))
        retVal = 1;

    return retVal;
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_AddBookmark_Local_InvalidParams(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    uint32_t param_count = 0;
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_ADD_BOOKMARK_INFO add_bookmark = {0};
    PPM_API_STRING snapshot_uri = {0};
    PPM_API_STRING annotation = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[param_count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    param_count++;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[param_count].params.content_identifier = cont_id;
    param_count++;

    snapshot_uri.pString = "http://sample_snapshoturi.jpg";
    snapshot_uri.string_len = strlen("http://sample_snapshoturi.jpg");

    annotation.pString = "Test Annotation";
    annotation.string_len = strlen("Test Annotation");

    add_bookmark.snapshot_uri = snapshot_uri;
    add_bookmark.annotation = annotation;
    add_bookmark.position = 12000;

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_START;
    bookmark_info.operation_param.add_bookmark = &add_bookmark;

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    params[param_count].params.bookmark_info = &bookmark_info;
    param_count++;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    printf("test_ppm_api_execute_request_AddBookmark_Local_InvalidParams: status: %d\n", status);

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_END;
    bookmark_info.operation_param.add_bookmark = &add_bookmark;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    printf("test_ppm_api_execute_request_AddBookmark_Local_InvalidParams: status: %d\n", status);

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
    bookmark_info.operation_param.add_bookmark = NULL;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    printf("test_ppm_api_execute_request_AddBookmark_Local_InvalidParams: status: %d\n", status);

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE;
    bookmark_info.operation_param.remove_bookmark = NULL;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    printf("test_ppm_api_execute_request_AddBookmark_Local_InvalidParams: status: %d\n", status);

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
    bookmark_info.operation_param.add_bookmark = &add_bookmark;

    params[param_count - 1].params.bookmark_info = NULL;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    printf("test_ppm_api_execute_request_AddBookmark_Local_InvalidParams: status: %d\n", status);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_AddBookmark_LocalWithoutAnnotation(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    uint32_t param_count = 0;
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_ADD_BOOKMARK_INFO add_bookmark = {0};
    PPM_API_STRING snapshot_uri = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[param_count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    param_count++;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[param_count].params.content_identifier = cont_id;
    param_count++;

    snapshot_uri.pString = "http://sample_snapshoturi.jpg";
    snapshot_uri.string_len = strlen("http://sample_snapshoturi.jpg");

    add_bookmark.snapshot_uri = snapshot_uri;
    add_bookmark.position = 12000;

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
    bookmark_info.operation_param.add_bookmark = &add_bookmark;

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    params[param_count].params.bookmark_info = &bookmark_info;
    param_count++;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    if (PPM_API_STATUS_OK == status)
    {
        status =
            PPM_API_ExecuteRequest(request_handle, 4321,
                                   execution_response_bookmark_local_clbk);
        CU_ASSERT(PPM_API_STATUS_OK == status);

        /* Wait for processing time */
        OSTimeDly(10);
        CU_ASSERT(g_execution_response_bookmark_local_request_handle ==
                  request_handle);
        CU_ASSERT(g_execution_response_bookmark_local_extra_info.type ==
                  PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
        CU_ASSERT(strncmp(g_execution_response_bookmark_local_extra_info.info.dest_identifier, "bookmark-1", 10)  ==
                  0);

        status = PPM_API_DestroyRequest(request_handle);
        CU_ASSERT(PPM_API_STATUS_OK == status);
    }
}

void test_ppm_api_execute_request_AddBookmarkWithoutSnapshotUriAndAnnotation(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    uint32_t param_count = 0;
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_ADD_BOOKMARK_INFO add_bookmark = {0};
    PPM_API_STRING annotation = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[param_count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    param_count++;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[param_count].params.content_identifier = cont_id;
    param_count++;

    add_bookmark.position = 12000;

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
    bookmark_info.operation_param.add_bookmark = &add_bookmark;

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    params[param_count].params.bookmark_info = &bookmark_info;
    param_count++;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    if (PPM_API_STATUS_OK == status)
    {
        status =
            PPM_API_ExecuteRequest(request_handle, 4321,
                                   execution_response_bookmark_local_clbk);
        CU_ASSERT(PPM_API_STATUS_OK == status);

        /* Wait for processing time */
        OSTimeDly(10);
        CU_ASSERT(g_execution_response_bookmark_local_request_handle ==
                  request_handle);
        CU_ASSERT(g_execution_response_bookmark_local_extra_info.type ==
                  PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
        CU_ASSERT(strncmp(g_execution_response_bookmark_local_extra_info.info.dest_identifier, "bookmark-1", 10)  ==
                  0);

        status = PPM_API_DestroyRequest(request_handle);
        CU_ASSERT(PPM_API_STATUS_OK == status);
    }
}
    

void test_ppm_api_execute_request_AddBookmark_LocalWithoutSnapshotUri(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    uint32_t param_count = 0;
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_ADD_BOOKMARK_INFO add_bookmark = {0};
    PPM_API_STRING annotation = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[param_count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    param_count++;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[param_count].params.content_identifier = cont_id;
    param_count++;

    annotation.pString = "Test Annotation";
    annotation.string_len = strlen("Test Annotation");

    add_bookmark.annotation = annotation;
    add_bookmark.position = 12000;

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
    bookmark_info.operation_param.add_bookmark = &add_bookmark;

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    params[param_count].params.bookmark_info = &bookmark_info;
    param_count++;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    if (PPM_API_STATUS_OK == status)
    {
        status =
            PPM_API_ExecuteRequest(request_handle, 4321,
                                   execution_response_bookmark_local_clbk);
        CU_ASSERT(PPM_API_STATUS_OK == status);

        /* Wait for processing time */
        OSTimeDly(10);
        CU_ASSERT(g_execution_response_bookmark_local_request_handle ==
                  request_handle);
        CU_ASSERT(g_execution_response_bookmark_local_extra_info.type ==
                  PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
        CU_ASSERT(strncmp(g_execution_response_bookmark_local_extra_info.info.dest_identifier, "bookmark-1", 10)  ==
                  0);

        status = PPM_API_DestroyRequest(request_handle);
        CU_ASSERT(PPM_API_STATUS_OK == status);
    }
}

void test_ppm_api_execute_request_AddBookmark_Local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    uint32_t param_count = 0;
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_ADD_BOOKMARK_INFO add_bookmark = {0};
    PPM_API_STRING snapshot_uri = {0};
    PPM_API_STRING annotation = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[param_count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    param_count++;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[param_count].params.content_identifier = cont_id;
    param_count++;

    snapshot_uri.pString = "http://sample_snapshoturi.jpg";
    snapshot_uri.string_len = strlen("http://sample_snapshoturi.jpg");

    annotation.pString = "Test Annotation";
    annotation.string_len = strlen("Test Annotation");

    add_bookmark.snapshot_uri = snapshot_uri;
    add_bookmark.annotation = annotation;
    add_bookmark.position = 12000;

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
    bookmark_info.operation_param.add_bookmark = &add_bookmark;

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    params[param_count].params.bookmark_info = &bookmark_info;
    param_count++;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_bookmark_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_bookmark_local_request_handle ==
              request_handle);
    CU_ASSERT(g_execution_response_bookmark_local_extra_info.type ==
              PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
    CU_ASSERT(strncmp(g_execution_response_bookmark_local_extra_info.info.dest_identifier, "bookmark-1", 10)  ==
                  0);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_RemoveBookmark_Local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    uint32_t param_count = 0;
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_REMOVE_BOOKMARK_INFO remove_bookmark = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[param_count].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    param_count++;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[param_count].params.content_identifier = cont_id;
    param_count++;

    remove_bookmark.bookmark_identifier.pString = "bookmark-1";
    remove_bookmark.bookmark_identifier.string_len = 10;

    bookmark_info.operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE;
    bookmark_info.operation_param.remove_bookmark = &remove_bookmark;

    params[param_count].item_indx = 0;
    params[param_count].parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    params[param_count].params.bookmark_info = &bookmark_info;
    param_count++;

    status = PPM_API_SetParameters(request_handle, param_count, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_bookmark_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_bookmark_local_request_handle ==
              request_handle);
    CU_ASSERT(g_execution_response_bookmark_local_extra_info.type ==
              PPM_API_RESPONSE_EXTRA_INFO_TYPE_NONE);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_bookmark_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_bookmark_local_request_handle = request_handle;
    if (extra_info != NULL)
    {
        memcpy(&g_execution_response_bookmark_local_extra_info, extra_info,
            sizeof(PPM_API_RESPONSE_EXTRA_INFO));
        if (PPM_API_RESPONSE_EXTRA_INFO_TYPE_NONE != extra_info->type)
        {
            strcpy(g_bookmark_identifier, extra_info->info.dest_identifier);
            g_execution_response_bookmark_local_extra_info.info.dest_identifier = g_bookmark_identifier;
        }
    }
    else
    {
        memset(&g_execution_response_bookmark_local_extra_info, 0x00,
            sizeof(PPM_API_RESPONSE_EXTRA_INFO));
    }
}

/*---------------------------------------------------------------------------*/
static CU_TestInfo ppm_test_bookmark[] = {
    {"[PPM : BOOKMARK Tests]  : Test for AddBookmark InvalidOperationType]",
     test_ppm_api_execute_request_AddBookmark_Local_InvalidParams},
    {"[PPM : BOOKMARK Tests]  : Test for AddBookmark]",
     test_ppm_api_execute_request_AddBookmark_Local},
    {"[PPM : BOOKMARK Tests]  : Test for AddBookmarkWithoutAnnotation]",
     test_ppm_api_execute_request_AddBookmark_LocalWithoutAnnotation},
    {"[PPM : BOOKMARK Tests]  : Test for AddBookmarkWithoutSnapshotUri]",
     test_ppm_api_execute_request_AddBookmark_LocalWithoutSnapshotUri},
    {"[PPM : BOOKMARK Tests]  : Test for AddBookmarkWithoutSnapshotUriAndAnnotation]",
     test_ppm_api_execute_request_AddBookmarkWithoutSnapshotUriAndAnnotation},
    {"[PPM : BOOKMARK Tests]  : Test for RemoveBookmark]",
     test_ppm_api_execute_request_RemoveBookmark_Local},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_ppm_bookmark_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[PPM_BOOKMARK_Tests]", init_ppm_test_bookmark_suit,
        cleanup_ppm_test_bookmark_suit, ppm_test_bookmark
    };
    return &this_suit_info;
}


