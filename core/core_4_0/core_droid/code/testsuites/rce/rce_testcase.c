/*********************************************************************
* Copyright (c) 2010   : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
**********************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : PPM-RCE(Personal Planner Manager - RCE feature)
*  File Name           : suite_rce.c
*  Author              : Akshay R
*  Originated          : 16/12/2014
*
*  Description         : This file contains PPM-RCE test-cases
*
*********************************************************************/
/* ANSI includes */
/* none */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "api_cmm.h"

/* Xtv includes */
#include "xtv1_037.h"

/* AppEngine Includes */
#include "locator.h"
#include "streamstate.h"

/* Other Module Includes */
#include "ceb_api.h"
#include "uplayer.h"
#include "apippm.h"
#include "ppm_helper.h"

/* Core includes */
#include "coredbg.h"
#include "stdint.h"
#include "ofs.h"

/* Core Droid includes */
#include "rce_testcase.h"
#include "testsuite.h"

/* MACRO DECLERATIONS */
#define TEST_RCE_QCIF_IMAGE_WIDTH                     (176)
#define TEST_RCE_QCIF_IMAGE_HEIGHT                    (144)
#define TEST_RCE_MAX_CONTENT_ID_LEN                   (100)
#define TEST_RCE_SEM_OS_TIMEOUT_IN_TICKS            (3*100)       /* 100 ticks is 1 second */
#define TEST_RCE_MAX_SNAPSHOT_RETRIES                   (4)

/* ENUMS DECLERATIONS */
/* none */

/* STRUCTURE & UNION DECLERATIONS */
/* none */

/* STATIC VARIABLE DECLERATIONS */
static PPM_API_CLIENT_HANDLE f_test_rce_ppm_clienthandle = PPM_API_INVALID_HANDLE;

/* These must be reset after every test-case by calling ResetTestVariables() */
static PPM_API_REQUEST_HANDLE f_test_rce_ppm_req_handle = PPM_API_INVALID_HANDLE;
static PPM_API_REQUEST_HANDLE f_test_rce_ppm_resp_handle = PPM_API_INVALID_HANDLE;
static PPM_API_REQUEST_STATUS f_test_rce_ppm_req_status = PPM_API_REQUEST_STATUS_OK;
static UBYTE f_test_rce_ppm_bookmark_id[CEB_MAX_BOOKMARK_ID_LEN];
static BOOLEAN f_test_rce_ppm_resp_received = FALSE;

    
/* GLOBAL VARIABLE DECLERATIONS */

/* STATIC FUNCTION DECLERATIONS */
static PPM_API_STATUS TEST_RCE_PPMExecuteResponseListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);
static void TEST_RCE_DummyCreateSnapshot (void);
static PLAYER_SESSION_HANDLE TEST_RCE_GetPrimaryContextPlayerHandle (void);
static BOOLEAN TEST_RCE_IsImageSizeNonZero (UBYTE *ofs_file_uri);
static void TEST_RCE_SetPPMContentIdParam (UBYTE *p_content_id, PPM_API_PARAMETER *ppm_param);
static void TEST_RCE_SetAddBookmarkParam (UBYTE *p_snapshot_uri, UBYTE *p_annotation, LONG position, PPM_API_PARAMETER *p_param);
static void TEST_RCE_FreeAddBookmarkParam (PPM_API_PARAMETER *p_param);
static void TEST_RCE_SetRemoveBookmarkParam (UBYTE *p_bookmark_id, PPM_API_PARAMETER *p_param);
static void TEST_RCE_FreeRemoveBookmarkParam (PPM_API_PARAMETER *p_param);
static void TEST_RCE_RemovePPMBookmark (UBYTE *p_content_id, UBYTE *p_bookmark_id);
static void TEST_RCE_ResetTestVariables (void);
static LONG TEST_RCE_GetCurrentPlayPosition (void);

/* STATIC FUNCTION Definitions */
static PPM_API_STATUS TEST_RCE_PPMExecuteResponseListener(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_API_USER_TAG                user_tag,
                                PPM_API_REQUEST_STATUS          status,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    if (request_handle != PPM_API_INVALID_HANDLE)
    {
        f_test_rce_ppm_resp_handle = request_handle;
        f_test_rce_ppm_resp_received = TRUE;
        f_test_rce_ppm_req_status = status;

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "TEST_RCE_PPMExecuteResponseListener", "PPM request status: %d", status));

        if ((status == PPM_API_REQUEST_STATUS_OK) &&
            (extra_info != NULL))
        {
            if ((PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == extra_info->type) &&
                (extra_info->info.dest_identifier != NULL))
            {
                strcpy((char*)f_test_rce_ppm_bookmark_id,(char*)extra_info->info.dest_identifier);
            }
        }

        CoreDroidSemPost();
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "TEST_RCE_PPMExecuteResponseListener", 
            "Request handle returned in invalid"));
    }

    return PPM_API_STATUS_OK;
}


/* Static Function Implementations */

/* 
   This function frames a Snapshot request and calls the CEB API to create snapshot.
   This needs to be called once after box boot-up to overcome the driver limitation
   which fails to provide the snapshot data the very first time.
*/
static void TEST_RCE_DummyCreateSnapshot (void)
{
    CEB_IN_PARAM in_params = {0};
    CEB_IN_PARAM_SNAPSHOT snapshot_param = {0};
    CEB_API_STATUS ceb_status = CEB_API_STATUS_ERROR;
    CEB_PLAYER_SESSION_HANDLE handle = PLAYER_HANDLE_ILLEGAL ;
    uint8_t num_params = 0;
    uint8_t uri[CEB_MAX_SNAPSHOT_URI_LEN] = {0} ;
    uint8_t uri_len = CEB_MAX_SNAPSHOT_URI_LEN ;
    uint8_t retry_count = 0;

    if ((handle = (CEB_PLAYER_SESSION_HANDLE) TEST_RCE_GetPrimaryContextPlayerHandle()) != PLAYER_HANDLE_ILLEGAL)
    {
        snapshot_param.format = CEB_IMAGE_ENCODING_TYPE_BMP;
        snapshot_param.resolution.height = TEST_RCE_QCIF_IMAGE_HEIGHT;
        snapshot_param.resolution.width = TEST_RCE_QCIF_IMAGE_WIDTH;
        
        in_params.param_type = CEB_IN_PARAM_TYPE_SNAPSHOT;
        in_params.param.p_snapshot = &snapshot_param;
        num_params = 1;

        for (retry_count = 0; retry_count < TEST_RCE_MAX_SNAPSHOT_RETRIES; retry_count++)
        {
            ceb_status = CEB_API_CreateSnapshot(handle,&in_params,num_params,&uri[0],&uri_len);
            if (ceb_status == CEB_API_STATUS_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "TEST_RCE_DummyCreateSnapshot", "Successfully created snapshot! File uri: %s. Delete and quit.", uri));
                (void) CEB_API_DeleteSnapshot(uri);
                break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "TEST_RCE_DummyCreateSnapshot", "snapshot creation failed with ceb status :%d. This is expected! Wait and try again.", ceb_status));
                CoreDroidSemPend(TEST_RCE_SEM_OS_TIMEOUT_IN_TICKS);
            }
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "TEST_RCE_DummyCreateSnapshot", "TEST_RCE_GetPrimaryContextPlayerHandle failed"));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
        "TEST_RCE_DummyCreateSnapshot", "Exit"));
}


/* Gets the unified player handle associated with the primary context-id */
static PLAYER_SESSION_HANDLE TEST_RCE_GetPrimaryContextPlayerHandle (void)
{
    USHORT context_id = 0;
    PLAYER_SESSION_HANDLE handle = PLAYER_HANDLE_ILLEGAL ;

    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        (void) PLAYER_GetSessionHandle(context_id, &handle);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "TEST_RCE_GetPrimaryContextPlayerHandle", "ENGAPIContextGetPrimaryContextID failed"));
    }

    return handle;
}

static BOOLEAN TEST_RCE_IsImageSizeNonZero (UBYTE *ofs_file_uri)
{
    OFS_OBJECT_ATTRIBUTES objectattr = {0};
    ULONG file_size = 0;
    STATUS status = NOT_OK;
    BOOLEAN is_non_zero = FALSE;
    
    status = APIOfsGetObjectAttributes(ofs_file_uri, &objectattr);
    if (status == OK)
    {
        file_size = objectattr.object_size.data[0];
        if (file_size == 0)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "TEST_RCE_IsImageSizeNonZero", "APIOfsGetObjectAttributes returned size as zero!"));
        }
        else
        {
            is_non_zero = TRUE;
        }

    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "TEST_RCE_IsImageSizeNonZero", "APIOfsGetObjectAttributes failed with status: %d", status));
    }

    return is_non_zero;
}

static void TEST_RCE_SetPPMContentIdParam (UBYTE *p_content_id, PPM_API_PARAMETER *ppm_param)
{
    ppm_param->item_indx = 0;
    ppm_param->parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    ppm_param->params.content_identifier = p_content_id;
}

static void TEST_RCE_SetAddBookmarkParam (UBYTE *p_snapshot_uri, UBYTE *p_annotation, LONG position, PPM_API_PARAMETER *p_param)
{
    PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info = NULL;
    PPM_API_ADD_BOOKMARK_INFO *p_add_bookmark = NULL;

    p_add_bookmark = (PPM_API_ADD_BOOKMARK_INFO*)APIMalloc(sizeof(PPM_API_ADD_BOOKMARK_INFO));
    memset(p_add_bookmark, 0, sizeof(PPM_API_ADD_BOOKMARK_INFO));
    p_add_bookmark->annotation.pString = p_annotation;
    p_add_bookmark->annotation.string_len = strlen((char*)p_annotation);
    p_add_bookmark->snapshot_uri.pString = p_snapshot_uri;
    p_add_bookmark->snapshot_uri.string_len = strlen((char*)p_snapshot_uri);
    p_add_bookmark->position = position;

    p_bookmark_info = (PPM_API_BOOKMARK_OPERATION_INFO*)APIMalloc(sizeof(PPM_API_BOOKMARK_OPERATION_INFO));
    memset(p_bookmark_info, 0, sizeof(PPM_API_BOOKMARK_OPERATION_INFO));
    p_bookmark_info->operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_ADD;
    p_bookmark_info->operation_param.add_bookmark = p_add_bookmark;

    memset(p_param, 0, sizeof(PPM_API_PARAMETER));
    p_param->item_indx = 0;
    p_param->parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    p_param->params.bookmark_info = p_bookmark_info;
}

static void TEST_RCE_SetRemoveBookmarkParam (UBYTE *p_bookmark_id, PPM_API_PARAMETER *p_param)
{
    PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info = NULL;
    PPM_API_REMOVE_BOOKMARK_INFO *p_rem_bookmark = NULL;

    p_rem_bookmark = (PPM_API_REMOVE_BOOKMARK_INFO*)APIMalloc(sizeof(PPM_API_REMOVE_BOOKMARK_INFO));
    memset(p_rem_bookmark, 0, sizeof(PPM_API_REMOVE_BOOKMARK_INFO));
    p_rem_bookmark->bookmark_identifier.pString = p_bookmark_id;
    p_rem_bookmark->bookmark_identifier.string_len = strlen((char*)p_bookmark_id);
    
    p_bookmark_info = (PPM_API_BOOKMARK_OPERATION_INFO*)APIMalloc(sizeof(PPM_API_BOOKMARK_OPERATION_INFO));
    memset(p_bookmark_info, 0, sizeof(PPM_API_BOOKMARK_OPERATION_INFO));
    p_bookmark_info->operation_type = PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE;
    p_bookmark_info->operation_param.remove_bookmark = p_rem_bookmark;

    memset(p_param, 0, sizeof(PPM_API_PARAMETER));
    p_param->item_indx = 0;
    p_param->parameter_type = PPM_API_PARAMETER_TYPE_BOOKMARK_INFO;
    p_param->params.bookmark_info = p_bookmark_info;
}

static void TEST_RCE_FreeAddBookmarkParam (PPM_API_PARAMETER *p_param)
{
    if (p_param->params.bookmark_info != NULL)
    {
        if (p_param->params.bookmark_info->operation_param.add_bookmark != NULL)
        {
            APIFree(p_param->params.bookmark_info->operation_param.add_bookmark);
        }
        APIFree(p_param->params.bookmark_info);
    }
}

static void TEST_RCE_FreeRemoveBookmarkParam (PPM_API_PARAMETER *p_param)
{
    if (p_param->params.bookmark_info != NULL)
    {
        if (p_param->params.bookmark_info->operation_param.remove_bookmark != NULL)
        {
            APIFree(p_param->params.bookmark_info->operation_param.remove_bookmark);
        }
        APIFree(p_param->params.bookmark_info);
    }
}

static void TEST_RCE_RemovePPMBookmark (UBYTE *p_content_id, UBYTE *p_bookmark_id)
{
    PPM_API_PARAMETER ppm_param[2];
    PPM_HELPER_PARAMS ppm_helper_params = { 0 };
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;

    TEST_RCE_SetPPMContentIdParam(p_content_id, &ppm_param[0]);
    TEST_RCE_SetRemoveBookmarkParam(p_bookmark_id, &ppm_param[1]);
    
    ppm_helper_params.client_handle = f_test_rce_ppm_clienthandle;
    ppm_helper_params.operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
    ppm_helper_params.count = 2;
    ppm_helper_params.response_clbk = TEST_RCE_PPMExecuteResponseListener;
    ppm_helper_params.ppm_params = ppm_param;

    ppm_status = PPM_HELPER_Execute(&ppm_helper_params, &f_test_rce_ppm_req_handle);
    if (ppm_status == PPM_API_STATUS_OK)
    {
        /* Wait for PPM Response */
        CoreDroidSemPend(TEST_RCE_SEM_OS_TIMEOUT_IN_TICKS);
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "TEST_RCE_RemovePPMBookmark", "PPM_HELPER_Execute for RemoveBookmarkID: %s failed with status: %d", p_bookmark_id, ppm_status));
    }

    TEST_RCE_FreeRemoveBookmarkParam(&ppm_param[1]);
}

static void TEST_RCE_ResetTestVariables (void)
{
    f_test_rce_ppm_bookmark_id[0] = '\0';
    f_test_rce_ppm_req_handle = PPM_API_INVALID_HANDLE;
    f_test_rce_ppm_req_status = PPM_API_STATUS_NOT_OK;
    f_test_rce_ppm_resp_received = FALSE;
}

static LONG TEST_RCE_GetCurrentPlayPosition (void)
{
    LONG position = -1;
    XCONNECTION xconnection;
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
    USHORT context_id = 0;

    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        if (OK == ENGAPIStreamStateGetCurrentDecoderInfoEx(
            context_id, &xconnection, &stream_type))
        {
            if (OK != ENGAPIStreamStateGetPlayPosition(xconnection, &position))
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                    "RCE_001_CreateSnapshotAndBookmarkSuccess", "ENGAPIStreamStateGetPlayPosition failed"));
                position = -1;
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAndBookmarkSuccess", "ENGAPIStreamStateGetCurrentDecoderInfoEx failed"));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "RCE_001_CreateSnapshotAndBookmarkSuccess", "ENGAPIContextGetPrimaryContextID failed"));
    }

    return position;
}
/* GLOBAL FUNCTION IMPLEMENTATIONS */

/******************************************************************************
 * Function Name : RCE_000_TestInit
 *
 * Description   : Initialize RCE Test suite.
 *                 1. Create Dummy Snapshot to overcome driver limitation.
 *                 2. Register with PPM as a client.
 *
 * Param         : [in]uint16_t indx,
 *                 [in]SYSTEMSTRING_Handle sys_str_handle, 
 *                 [in]GSA_SEARCH_CONFIGURATIONS *search_cfg,
 *                 [in]GSA_PARAMETER_BAG_PARAMETER *param_bag,
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS RCE_000_TestInit (void)
{
    STATUS status = OK;
    
    TEST_RCE_DummyCreateSnapshot();
    (void) PPM_API_RegisterClient("RCE_CoreDroid", &f_test_rce_ppm_clienthandle);
    if (f_test_rce_ppm_clienthandle == PPM_API_INVALID_HANDLE)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
            "TestSuite_Rce", "PPM_API_RegisterClient failed. Returning ERROR"));

        status = NOT_OK;
    }

    return (status);
}

/******************************************************************************
 * Function Name : RCE_001_CreateSnapshotAddAndRemoveBookmark_Success
 *
 * Description   : This test-case creates snapshot using CEB API and Adds it as a
 *                 bookmark using PPM APIs.
 *
 *                 1. Get the current context from AppEngine.
 *                 2. Get the Unfied player handle associated with the context.
 *                 3. Set CEB Snapshot params and call CEB API to create snapshot.
 *                 4. Validate snapshot file uri (OFS file uri)
 *                 5. Add Bookmark using PPM APIs (Update Operation)
 *                 6. Remove the created Bookmark using PPM APIs
 *                 7. Clean-up by in case of any failure.
 *
 * Param         : None
 * 
 * Return        : STATUS,  OK - on success
 *                          NOT_OK - on failure
 *****************************************************************************/
STATUS RCE_001_CreateSnapshotAddAndRemoveBookmark_Success (void)
{
    PPM_HELPER_PARAMS ppm_helper_params = { 0 };
    PPM_API_PARAMETER ppm_param[2] = {0};
    CEB_IN_PARAM in_params = {0};
    CEB_IN_PARAM_SNAPSHOT snapshot_param = {0};
    uint8_t snapshot_uri[CEB_MAX_SNAPSHOT_URI_LEN] = {0} ;
    uint8_t content_id[TEST_RCE_MAX_CONTENT_ID_LEN];
    CEB_API_STATUS ceb_status = CEB_API_STATUS_ERROR;
    CEB_PLAYER_SESSION_HANDLE handle = 0 ;
    LONG position = -1;
    uint8_t *annotation = "annotation";
    USHORT content_id_len = TEST_RCE_MAX_CONTENT_ID_LEN;
    STATUS status = NOT_OK;
    UBYTE uri_len = CEB_MAX_SNAPSHOT_URI_LEN;
    UBYTE num_params = 0;
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "Entry"));

    do
    {
        TEST_RCE_ResetTestVariables();
        
        if ((handle = (CEB_PLAYER_SESSION_HANDLE) TEST_RCE_GetPrimaryContextPlayerHandle()) == PLAYER_HANDLE_ILLEGAL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "TEST_RCE_GetPrimaryContextPlayerHandle failed"));
            status = NOT_OK;
            break;
        }

        snapshot_param.format = CEB_IMAGE_ENCODING_TYPE_BMP;
        snapshot_param.resolution.height = TEST_RCE_QCIF_IMAGE_HEIGHT;
        snapshot_param.resolution.width = TEST_RCE_QCIF_IMAGE_WIDTH;
        
        in_params.param_type = CEB_IN_PARAM_TYPE_SNAPSHOT;
        in_params.param.p_snapshot = &snapshot_param;
        num_params = 1;

        ceb_status = CEB_API_CreateSnapshot(handle,&in_params,num_params, &snapshot_uri[0],&uri_len);
        if (ceb_status != CEB_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "snapshot creation failed with ceb status :%d", ceb_status));
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "Successfully created snapshot! File uri: %s", snapshot_uri));

        /* Check if the size of the snapshot file is non-zero */
        if (TEST_RCE_IsImageSizeNonZero(snapshot_uri) == FALSE)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "The snapshot file has no content! Test failed."));
            status = NOT_OK;
            break;
        }

        /* Check PPM Client */
        if (PPM_API_INVALID_HANDLE == f_test_rce_ppm_clienthandle)
        {   
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "PPM Client registeration has failed"));
            status = NOT_OK;
            break;
        }

        if (PLAYER_GetContentID(handle, content_id, &content_id_len) != PLAYER_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "Falied to get content-id from PLAYER"));
            status = NOT_OK;
            break;
        }

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "Content-ID: %s", content_id));

        position = TEST_RCE_GetCurrentPlayPosition();
        if (position == -1)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "TEST_RCE_GetCurrentPlayPosition failed"));
            status = NOT_OK;
            break;
        }

        num_params = 0;
        TEST_RCE_SetPPMContentIdParam(content_id, &ppm_param[num_params]);
        num_params++;
        TEST_RCE_SetAddBookmarkParam(snapshot_uri, annotation, position, &ppm_param[num_params]);
        num_params++;

        ppm_helper_params.client_handle = f_test_rce_ppm_clienthandle;
        ppm_helper_params.operation_type = PPM_API_REQUEST_OPERATION_TYPE_UPDATE;
        ppm_helper_params.response_clbk = TEST_RCE_PPMExecuteResponseListener;
        ppm_helper_params.ppm_params = ppm_param;
        ppm_helper_params.count = num_params;
        if (PPM_HELPER_Execute(&ppm_helper_params, &f_test_rce_ppm_req_handle) != PPM_API_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "PPM_HELPER_Execute Falied"));
            status = NOT_OK;
            break;
        }

        CoreDroidSemPend(TEST_RCE_SEM_OS_TIMEOUT_IN_TICKS);
        if ((f_test_rce_ppm_resp_received == FALSE) ||
            (f_test_rce_ppm_resp_handle != f_test_rce_ppm_req_handle))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", 
                "PPM response not received or handle do not match. Req handle: %d, Resp handle: %d", 
                f_test_rce_ppm_req_handle, f_test_rce_ppm_resp_handle));
            status = NOT_OK;
            break;
        }

        if (f_test_rce_ppm_req_status != PPM_API_REQUEST_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "PPM Add Operation failed"));
            status = NOT_OK;
            break;
        }

        /* Reset snapshot uri as it is no longer valid */
        snapshot_uri[0] = '\0';

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
            "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "Bookmark Added successfully, ID: %s", f_test_rce_ppm_bookmark_id));
  
        /* Reset test variables and Remove Bookmark */
        f_test_rce_ppm_resp_received = FALSE;
        f_test_rce_ppm_req_status = PPM_API_STATUS_NOT_OK;

        TEST_RCE_RemovePPMBookmark(content_id,f_test_rce_ppm_bookmark_id);
        if ((f_test_rce_ppm_resp_received == FALSE) ||
            (f_test_rce_ppm_resp_handle != f_test_rce_ppm_req_handle))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", 
                "PPM response not received or handle do not match. Req handle: %d, Resp handle: %d", 
                f_test_rce_ppm_req_handle, f_test_rce_ppm_resp_handle));
            status = NOT_OK;
            break;
        }
        f_test_rce_ppm_bookmark_id[0] = '\0';
        

        if (f_test_rce_ppm_req_status != PPM_API_REQUEST_STATUS_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, 
                "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "PPM Remove Operation failed"));
            status = NOT_OK;
            break;
        }

        /* All-Success */
        snapshot_uri[0] = '\0';
        status = OK;
    }while (0);


    /* Clean-up */
    if (strlen((char*)f_test_rce_ppm_bookmark_id) != 0)
    {
        TEST_RCE_RemovePPMBookmark(content_id,f_test_rce_ppm_bookmark_id);
    }
    
    if (num_params == 2)
    {
        TEST_RCE_FreeAddBookmarkParam(&ppm_param[1]);
    }

    if (strlen((char*)snapshot_uri) != 0)
    {
        (void) CEB_API_DeleteSnapshot(snapshot_uri);
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "RCE_001_CreateSnapshotAddAndRemoveBookmark_Success", "EXIT status: %d", status));

    return status;
}

